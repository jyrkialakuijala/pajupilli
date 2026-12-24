# Vibrato engines: a catalogue

What makes a note waver in pajupilli, engine by engine: where the code is, what physically moves,
its rate, depth and onset, and who decides it. Read from the sources on 2026-11-30; the numbers are
the defaults in the code. Nothing here was measured or listened to for this catalogue.

There is no single vibrato. There are fourteen pitch engines (section 2), one shared set of orders
from the director (section 1), and ten relatives that waver the level or the tone, not the pitch
(section 3).

Sections 5 to 9 look outward from the catalogue: the wider family of vibrato-like motion, every
General MIDI instrument's verdict, vibrato in time and together, and its speed as feel.

## 0. At a glance

| # | Engine | Code | Plays | What moves | Rate | Depth | Comes in |
|---|---|---|---|---|---|---|---|
| 1 | The breathing phasor | `src/performer.h` `Vibrato` | flutes, reeds, brass, bowed strings | (it is only the oscillator) | the player's, wandering 15 % | wandering 20 % | after 0.3 s, over 0.4 s |
| 2 | Flute breath | `src/player.cc` | flute, piccolo, recorder, ocarina, shakuhachi, pan flute | lung pressure; the throat; a pan flute's hand | 5 Hz | 5 % of the pressure | engine 1's |
| 3 | Reed breath and jaw | `src/reedplayer.cc` | oboe, bassoon, saxophones, duduk, shawm; clarinet none | lung pressure, or the lip force on the reed | 5 Hz | 5 % (oboe half) | engine 1's |
| 4 | Brass breath | `src/hornplayer.cc`, `src/brasssect.cc` | horn, trumpet, trombone, tuba; the section | lung pressure | 5 Hz | 5 %; in a section far less | engine 1's; a section after 0.6 s |
| 5 | The bow hand's finger | `src/bassinst.cc` `BowPlayer` | violin, viola, cello, double bass, string sections | the stopping finger rocks | 6.5 / 6.1 / 6.0 / 4.25 Hz | 12 / 12 / 10 / 0 cents, wider up the neck | the director's delay, over 0.15 s |
| 6 | Plucked upright bass | `src/bassinst.cc` `BassPlayer` | the plucked double bass | the stopping finger rocks | 4.25 Hz, a plain sine | 11.5 cents | after 0.25 s, over 0.3 s |
| 7 | Fretless bass | `src/fretless.cc` | fretless bass | the finger on the board | 4.6 to 5.4 Hz, a plain sine | 10 cents, wider up the neck | after 0.2 to 0.35 s, over 0.2 s |
| 8 | Guitar left hand | `src/guitarinst.cc` | nylon, steel, electric, lead guitars | the string pushed sideways: only up | 5.0 to 6.2 Hz | up to 14 cents; a lead's 12 to 30 | after 0.6 s alone, over 0.4 s |
| 9 | Jazz guitar | `src/jazzguitar.cc`, `src/jazzplan.cc` | the jazz guitar | as 8 | 5.2 Hz | planned 5 to 14 cents; else 6 | planned, 0.2 to 0.7 s; else 0.7 s |
| 10 | Bowed fiddle (modal) | `src/modalinst.cc` | fiddle | the bowed mode's frequency | 5.5 Hz, a plain sine | 20 cents | over 0.4 s |
| 11 | Choir singer | `src/choir.cc`, `src/singer.cc` | choir aahs, voice oohs, the pad choir | the folds' pitch | 5.3 Hz, each singer its own | 35 cents, each its own | after 0.3 s, over 0.35 s |
| 12 | Lead singer | `src/jazzsinger.cc` | the jazz singer (`voice-lead` in a file) | the sung pitch line given to the voice | 5.4 Hz | 30 cents | by school: late, or all through |
| 13 | Synth voice LFO | `src/lead.cc` | synth leads, pads | the oscillator's control voltage | 5 Hz, each note within 15 % | the patch's knob | after 0.35 s, over 0.6 s |
| 14 | Lead echo's wheel | `src/leadecho.h` | a synth lead's echo | the echo's delay time | 2 turns a quarter note | 15 cents | by the harmony |

## 1. The orders: who asks for vibrato

**The director** (`src/director.cc`) gives every note of every part three numbers in its cue:
depth (x the player's own), delay (s into the note), rate (x the player's own).

| Reading | Depth | Delay | Which notes |
|---|---|---|---|
| Baroque | 0.5 | 0.35 s | long notes only (half a second or more): an ornament |
| Romantic | 1.0; short notes 0.3 | 0.12 s | every note of 0.25 s or more |
| Otherwise | 0.8 | 0.2 s | notes of 0.3 s or more |

- A phrase's climax x1.3, its last note x0.7. The rate is 1, +0.04 in a Romantic reading, +0.03 for
  an accent.
- `PJ_DIRECTOR_VIB` scales it; `PJ_DIRECTOR_VIBALL=0` keeps it from parts the director otherwise
  leaves alone. `PJ_NOTE_VIB` gives one test note a cue.

**Later hands on the cue** (`src/midifile.cc`):

- A solo line's long last note, the band playing on: depth 1, beginning at 45 % of the note (at
  most 1.5 s in).
- Arabic pieces (`PJ_MAQAM_VIB`): vibrato is an ornament. Only a phrase's end, a peak, the longest
  note in three seconds, or a note a slide settled on gets it, a third of the note in, slower and
  wider; half as wide on a neutral degree; every other note plain.
- The hazzah, on the note a slide settles on (`src/zahfa.h`): depth x1.3, delay 0.12 s, rate x0.85.

- **A long note's vibrato placed** (2026-12-01; `VibratoWheel.md` 5.3): what accompanies gets
  down to x0.65 and up to one note in three plain. A leading line's note of 1.5 s or more at a phrase's end,
  climax or turn begins its vibrato about half way when exposed, earlier or not at all with a
  lot sounding above it. Such a note beginning a phrase goes late, at once, or plain.
  `PJ_VIB_PLACE=0` turns it off.

**Who obeys what:**

| Player | Depth | Rate | Delay |
|---|---|---|---|
| flutes, reeds, brass solo, synth leads | yes | yes | yes, from 2026-12-01 (`PJ_VIB_CUEDELAY=0`: their own onset) |
| plucked upright | yes | yes | no: its own onset |
| fiddle | yes | no: 5.5 Hz | no: its own |
| bowed strings | yes | yes | yes |
| fretless bass | yes (0 to 2.5) | yes (0.6 to 1.5) | no: its own |
| brass section | yes | no | no: its own 0.6 s |
| lead singer | yes | yes (0.5 to 1.6) | yes, unless its school overrides |
| guitars, choir | no: they decide themselves | | |

**Live** (`src/live.cc`): CC 73 sets the depth (0 to 0.15), CC 74 the rate (4 to 7 Hz); the start
is 0.05, or a synth patch's own. The mod wheel (CC 1) is not vibrato on most instruments: see
section 3.

**The long note** (`src/longnote.h`): once the vibrato is in, a long note sinks less in its later
part (up to three quarters less).

## 2. The pitch engines

### 2.1 The breathing phasor (`Vibrato`, `src/performer.h`, `src/performer.cc`)

The shared oscillator of the winds and the bowed strings. A complex number turned each block, its
length held at 1, so its speed can change without a jump.

- **Speed** wanders 15 % (a noise through two 0.15 s low-passes, `PJ_VIBRATETAU`); harder breath
  support turns it up to 3 % faster.
- **Depth** wanders 20 % (0.6 s low-passes). `PJ_VIBNOISE` scales both wanders.
- **Onset**, new at each attack: nothing for 0.3 s (give or take 30 %), then in over 0.4 s along a
  curve of a random power. One note in ten starts at 55 to 80 % of its rate and speeds up.
- **Each player its own**: rate 8 % either way, depth 15 %, phase anywhere.

### 2.2 Flute breath (`src/player.cc`)

- The phasor pulses the lung pressure: `lung x (1 + depth x pulse)`, depth 0.05 x the cue.
- A share can go to the throat instead: the glottis narrows and pulses (`PJ_VIBTHROAT`, 0).
- **Pan flute**: depth x1.6 (`PJ_PAN_VIB`), and the player chooses the kind per note: a deeper cue
  gives more hand (the instrument rocked under the lips, the rim covered more and less, flatter
  when covered; `PJ_PAN_HAND` 0.35), a quicker cue more throat; high pipes take less hand.

### 2.3 Reed breath and jaw (`src/reedplayer.cc`)

- One number per instrument (`vib` in its reed design) splits the pulse: 0 is all breath (oboe,
  bassoon, duduk, shawm), 1 all jaw (saxophones: the lip force on the reed x `1 + 2 x depth x pulse`).
- Below 0 the instrument plays straight: the clarinet.
- The oboe's breath vibrato is half the other winds' (`vibScale`).

### 2.4 Brass breath (`src/hornplayer.cc`, `src/brasssect.cc`)

- Solo: the lung pressure pulsed, as the flute's.
- **A section** rations it: none under 0.6 s; then the lead half the director's depth; the other
  trumpets a fifth of it from 0.9 s, and not in a unison; trombones, tuba and horns that do not
  lead none. Without a cue the depth is `PJ_BRASS_VIB` 0.6 in the director's place.

### 2.5 The bow hand's finger (`src/bassinst.cc` `BowPlayer`, `src/bass.cc`)

- The phasor rocks the stopping finger: the string's stopped length changes. No vibrato on an open
  string or a harmonic.
- **Own depth** per instrument, cents each way in the first position: violin 12, viola 12, cello
  10, double bass 0. Up the neck the same finger travel is wider, to 3.5 x. `PJ_ARCO_VIB` scales it.
- **Rate**: 5 Hz x the instrument's factor: violin 1.30, viola 1.22, cello 1.2, double bass 0.85.
- The director's depth scales the own depth; its delay (plus the seat's) starts a 0.15 s ramp. The
  phasor's own 0.3 s onset applies as well.
- A live knob adds on top: 230 cents x the knob (0.05 gives 11.5).
- **A solo cello or bowed double bass heard alone** shakes wider and with more variety (the owner, 2026-12-24: "much more
  vibrato in exposure than they would use naturally", "also more variance"; heard: "much better"). The planner
  (`src/midifile.cc`) gives each note its exposure, 1 / (1 + c^2) with c the other parts sounding with it (the melody's part
  at least 0.6, Baroque a third), followed over 2 s, and its feeling: climax, level, a higher or louder note up, a phrase's
  beginning and end down, a slow 1/f drift. The hand (`BowPlayer::vibNatural`): width x (1 + `PJ_VIB_EXPOSED` (0.6; 0: as
  before) x the exposure) x 2^(+-`PJ_VIB_EXPOSED_WIDTH`, 0.5), at most x2.2; rate x 2^(+-`PJ_VIB_EXPOSED_RATE`, 0.2). The
  double bass has 11 cents by the exposure where it is straight otherwise. Not in a section. `PJ_VIB_EXPOSED_LOG=1` lists it.
- **In a section** (`vary`, `src/stringsect.cc`): each seat's rate 12 % either way, depth 30 %,
  start up to 0.15 s later; each section has shared habits on top (rate 7 %, depth 15 %).

### 2.6 Plucked upright bass (`src/bassinst.cc` `BassPlayer`)

- A plain sine at 0.85 x 5 Hz, 230 cents x the depth (0.05 x the cue: 11.5 cents), in from 0.25 s
  over 0.3 s, on stopped notes only.
- The second note of a pair blooms: its own 12 cents from 80 ms.

### 2.7 Fretless bass (`src/fretless.cc`)

- A plain sine per string, the player's rate 4.6 to 5.4 Hz, 10 cents (x `PJ_FRETLESS_VIB`), 25 %
  wider an octave up the neck; after 0.2 to 0.35 s on a held note, in over 0.2 s.
- The mod wheel adds up to 25 cents at once. A phrase that should sing straight gets none.

### 2.8 Guitar left hand (`src/guitarinst.cc`)

- The finger pushes the string sideways: the pitch only rises (`0.5 - 0.5 cos`), never goes flat.
- **Which notes**: decided per note by string and fret (the B and G strings between the fifth and
  tenth fret best; never an open string; the low E never). A lone note with nothing new for 0.6 s
  gets it (0.45 s after busy playing, 0.9 s after slow); out at once when a note comes.
- **Depth** up to 14 cents x the string's and the neck's ease; `PJ_GUITAR_VIBRATO` scales, 0 none.
- **A distorted lead's** single held note from E3 up: 12 to 30 cents (`PJ_EGTR_WIDE`).
- **Riffs and lines** (`src/riffplan.cc` `planSettled`): on the chord's root or fifth it is
  sometimes left out, sometimes later.
- A note already pushed up to mend a major chord's tuning takes 60 % of the depth.

### 2.9 Jazz guitar (`src/jazzguitar.cc`, `src/jazzplan.cc`)

- The same push, at 5.2 Hz.
- **Planned** (`PJ_JAZZ_VIB`): a long fretted note gets 5 to 14 cents by its length, beginning at
  45 % of its sounding time (0.2 to 0.7 s in); on the chord's root or fifth only 40 % of the
  times, and then 60 % as deep; a phrase's last note 15 % deeper.
- **Unplanned**: a single held note, nothing new for 0.7 s: 6 cents.

### 2.10 Bowed fiddle (`src/modalinst.cc`)

- A plain 5.5 Hz sine on the bowed mode's frequency, 400 cents x the depth (0.05: 20 cents), in
  over 0.4 s. The sitar, banjo, shamisen and koto share the code but only bend; they have no vibrato.

### 2.11 Choir singer (`src/choir.cc`, `src/singer.cc`)

- A plain sine on the folds' pitch, with a slow drift of a few cents beside it.
- **Each singer its own**, fixed for the seat: rate 5.3 Hz give or take 0.35 (and 8 % more in the
  voice itself), extent 35 cents give or take 12, x the part's (basses 0.7 to sopranos 1.2) and the
  variant's; beginning 0.3 s give or take 0.1, in over 0.35 s.
- The pad choir's singers (`src/lead.cc`) take their depth and rate from the synth's LFO settings.

### 2.12 Lead singer (`src/jazzsinger.cc`)

- The singer writes a line of pitch and vibrato rate over each phrase and hands it to the voice:
  30 cents (`PJ_SINGER_VIB`) at 5.4 Hz (`PJ_SINGER_VIB_HZ`), x the director's.
- **Without a director**: only notes longer than 0.45 s, from 0.25 s in.
- **A man scatting** a long note: four times in five the vibrato comes about half-way through,
  15 % from the start, 5 % a trace at the end; deeper over a rich harmony, shallower in a busy band.
- **The classical styles**: all through every note over 0.3 s, from 0.06 s in, 8 % quicker.
- **How it comes in**: grows over 0.2 s and eases over the last 60 ms; 40 % of the notes with time
  for it begin at 70 % of the rate and reach it in 0.6 s (`PJ_SINGER_VIB_QUICKEN`, `_FROM`, `_S`).
- The practice sings without vibrato.
- **With another lead singer in the piece** (from 2026-12-01) its rate wanders 4 % within a few pulses
  (`PJ_SINGER_VIB_WANDER`), and the two vibratos are drawn near each other on some notes they hold
  together (`PJ_SINGER_MEET`): `VibratoWheel.md` 5.4. Alone it is the steady sine it was.

### 2.13 Synth voice LFO (`src/lead.cc`)

- Each voice has its own free-running phasor on the oscillator's control voltage, never reset: the
  voices drift in and out of step. Speed wanders 10 %, depth 20 % (`PJ_VIBNOISE`).
- **Per note**: depth 35 % either way, rate 15 % (`PJ_VIBSPREAD`); nothing for 0.35 s, then in over
  0.6 s; one note in ten starts slow. A slurred note keeps its predecessor's.
- **Depth**: 2 semitones x the depth setting (0.05 x the cue: 10 cents); a patch may set its live
  start (the halo pad does).
- `PJ_LEAD_SETTLED` (0): roots and fifths get none, or later, as the guitars'.

### 2.14 Lead echo's wheel (`src/leadecho.h`, `src/midifile.cc`)

- The echo's delay time swings: 15 cents (`PJ_LEAD_ECHO_VIB`), two turns a quarter note
  (`PJ_LEAD_ECHO_VIBBEATS`), drawn to the song's beat so the pitch is true on the beat. Left and
  right swing opposite. Its speed wanders 5 %.
- On roots and fifths none or later (`PJ_SETTLED` 1); a long held note's wheel tires and slows.

## 3. Relatives: the level or the tone wavers, not the played pitch

| Thing | Code | What it is | Rate | Set by |
|---|---|---|---|---|
| Organ tremulant | `src/organwind.h`, `src/organ.cc` | a beater on the regulator's top: the wind pressure swings, pipes follow in pitch and level | 5.5 Hz (the Positiv's 5 % quicker, lighter) | stops `tremsw`, `trempos`; `PJ_TREM_RATE`, `PJ_TREM_DEPTH` |
| Tone-wheel scanner | `src/tonewheel.cc` | a delay line read back and forth: V1 to V3 a third, a half, all of 0.55 ms; C1 to C3 the same mixed with the dry | 6.87 Hz, following the mains | the registration; the plan switches a manual's tab (`src/tonewheelplan.cc`) |
| Rotary speaker | `src/rotary.cc` | horn and drum turning: Doppler, level and tone | horn 0.80 or 6.67 Hz, the drum 1.6 x slower; the motors hunt 1 to 3 % | mod wheel from 64 fast, CC 82; tone-wheel organ, electric pianos, FM piano |
| Tine piano "vibrato" | `src/tinepiano.cc` | a square wave lights two lamps in turn: the sound moves left and right | 4.5 Hz (2.0 to 6.6) | K3, K4; `PJ_TINEPIANO_VIB_HZ`, `PJ_TINEPIANO_VIB` |
| Electric grand tremolo | `src/electricgrand.cc` | a sine oscillator on two light cells: each side dips 8 dB | 0.7 to 13 Hz by its speed knob | K4, K5 |
| Vibraphone motor | `src/modalinst.cc` | discs over the tubes: bar and tube couple and uncouple | 0.7 Hz; to 5 Hz by the mod wheel | planned as a vibist sets it (on the eighths in a band, 0.7 to 1.3 Hz alone) |
| Harmonica hands | `src/harmonica.cc` | the cupped hands flutter open | 6.5 Hz, wandering 12 % | mod wheel, or the player's habit after 0.35 s |
| Bowed tremolo | `src/bassinst.cc`, `src/stringsect.cc` | the bow shakes | 13 strokes a second, 15 % loose | tremolo strings; the mute pad |
| Fretless bass chorus | `src/fretless.cc` | a delay swept 7 +- 2 ms, left against right | 0.6 Hz | `PJ_FRETLESS_CHORUS` (0) |
| Synth chorus, ensemble, phaser | `src/lead.cc` | swept delays and notches | 0.6, 0.83 and 6 Hz | the patch |

Also near: the accordion's musette (three reed sets beating, `src/accordion.h`), the tape echo's
wow and flutter (`src/echoes.h`), the synth oscillator's 62 shape LFOs (`src/clockosc.h`: they move
the wave's shape, its period kept), the timpani's roll on the mod wheel, flutter tonguing (27 Hz).

## 4. What the catalogue shows

- **Three oscillator kinds.** A wandering phasor with a random onset (engines 1 to 5 and 13); a
  plain fixed sine (6, 7, 10, 11); a one-sided push (8, 9). The phasor is written twice, once for
  players and once for the synth voice, with different wander amounts.
- **The director's delay was mostly unheard** when this was written: only the bowed strings and
  the lead singer used it. From 2026-12-01 the winds, the solo brass and the synth leads hear it
  too (`VibratoWheel.md` 5.3).
- **The double bass under the bow has no own vibrato** (its depth is 0; 11 cents in Romantic pieces and, by its exposure,
  heard alone: 2.5), while the plucked one has
  11.5 cents at a cue of 1.
- **Guitars and the choir ignore the director** and decide by their own rules.
- **Arabic ornament vibrato** reaches a player only as far as that player obeys the cue: fully on
  bowed strings and the singer, depth and rate only on winds.

## 5. The wider family: what counts as vibrato

Sections 5 to 9 were added on 2026-11-30 from three notes of the owner's (the kinds of
vibrato-like modulation; synchronised vibrato; slow vibrato as "laid back"). "Has today" is read
from the sources. The verdicts are proposals for the ear, not findings: nothing was rendered or
listened to for them.

True vibrato moves the pitch. Around it lie ways of getting the same warmth or life by moving
something else. The kinds, and where pajupilli has each:

| Kind | What moves | In pajupilli |
|---|---|---|
| Pitch | the played pitch, to and fro | bowed strings, basses, singers, fiddle, synth LFO |
| Breath (intensity) | the pressure: loudness first, pitch and tone after it | flutes, oboe, bassoon, brass |
| Jaw or lip | the reed's or the lips' setting: pitch first | saxophones |
| String push | the string's tension, one way only | guitars |
| Timbral | a resonance or filter, the pitch still | pan flute's hand, harmonica's hands, the wah pedals, vibraphone motor |
| Level (tremolo) | loudness only | tine piano and electric grand (left against right), bowed tremolo, rolls |
| Swept delay | a delay line's length: chorus, ensemble, tape wow | synth chorus, scanner, fretless chorus, lead echo's wheel, the tape echo |
| Rotary | a turning horn: Doppler, level and tone together | organs, electric pianos |
| Phasing | moving notches, the pitch still | the sweep pad |
| Beating | two sounders a little apart, no oscillator at all | `Detuning.md` |
| One-way glide | a scoop or fall, not a to-and-fro | slides, the zahfa, the singer's ways, a drum's falling pitch |
| Shifting, grains | every partial moved by the same hertz; pitch scattered grain by grain | nowhere |

Two remarks from the note that bear on a physical model:

- **Breath vibrato is not a pitch vibrato.** It is loudness and tone, with the pitch following
  only as far as the instrument's lips, reed or jet give. That is right for a flute. On brass
  it leaves out the lips and the slide, which are the main ways.
- **A string's vibrato is strongest in the upper partials,** because the moving pitch rides
  them over the body's peaks and dips. That needs the body's upper resonances to be there
  (`Resonances.md`, section 4): a violin alone has none above 1 kHz today.

## 6. Instrument by instrument: General MIDI 1 to 128

Verdicts: **enough**; **none, rightly**; **try** (a proposal); **check** (something to verify).

### Pianos (1 to 8)

| # | Instrument | Has today | Verdict |
|---|---|---|---|
| 1, 2 | grand, bright | none; its life is the unisons and the two directions of each string | none, rightly |
| 3 | electric grand | tremolo, left against right, 0.7 to 13 Hz by its knobs | enough. Try: a chorus as a recording choice by era |
| 4 | honky-tonk | strings about 1 Hz apart: beating is its vibrato | enough |
| 5 | electric piano 1 (tines) | the lamps' left-right tremolo at 4.5 Hz; the rotary pair by style | enough. Try: a phaser as a choice for 1970s ballads; the tremolo in time with the song (section 7) |
| 6 | electric piano 2 (FM) | generators 1/7 Hz apart, the voice's operator detune, the rotary pair as an output | try: a chorus as its 1980s ballad output; 1/7 Hz is far slower than one |
| 7 | harpsichord | none | none, rightly: a plucked key cannot |
| 8 | clavi | beating keys, a wah pedal, an envelope filter | enough. Try: the foot rocking the wah with the rhythm, planned |

### Chromatic percussion (9 to 16)

| # | Instrument | Has today | Verdict |
|---|---|---|---|
| 9, 10, 11 | celesta, glockenspiel, music box | none | none, rightly |
| 12 | vibraphone | the motor: 0.7 Hz, to 5 Hz, planned as a vibist sets it | enough |
| 13, 14 | marimba, xylophone | none | try: a long note in a slow piece rolled, as the timpani's is |
| 15 | tubular bells | each partial a doublet: a slow warble of its own, about 1.5 Hz at C5 | enough |
| 16 | dulcimer | courses about a cent apart: shimmer | enough. Try: rolled long notes |

### Organs and free reeds (17 to 24)

| # | Instrument | Has today | Verdict |
|---|---|---|---|
| 17, 18, 19 | drawbar, percussive, rock organ | the scanner (6.87 Hz) and the rotary speaker, both planned | enough |
| 20 | church organ | the tremulant (5.5 Hz) by stop; the céleste's beat | enough |
| 21 | reed organ | a céleste row, drawn by plan in slow pieces (`PJ_HARM_PLAN`, 2026-12-03) or by `PJ_HARM_REG`; the mod wheel the feet's tremolo (`PJ_HARM_TREMOLO`); no tremolo stop | done: to be heard |
| 22 | accordion | the musette: 3.5 beats a second at A4, always | try: the musette by style (dry for jazz and classical); a bellows shake on fast repeated chords |
| 23 | harmonica | the hands' flutter at 6.5 Hz, the hands opening at phrase ends, bends | try: the throat's vibrato on a held, bent note: pitch, not hands |
| 24 | bandoneon | none: its two reeds a pure octave | try: the bellows shaken from the knee on long notes |

### Guitars (25 to 32)

| # | Instrument | Has today | Verdict |
|---|---|---|---|
| 25 | nylon guitar | the sideways push: the pitch only rises | try: the classical way instead, the finger rocking along the string: both ways, smaller |
| 26 | steel guitar | the push | enough |
| 27 | jazz guitar | planned: 5 to 14 cents at 5.2 Hz, from 45 % of the note | enough |
| 28 | clean electric | the push | enough. Try: an amplifier tremolo or a chorus by era |
| 29 | muted guitar | none on short notes | none, rightly |
| 30, 31 | overdriven, distortion | the push; a lead's held note 12 to 30 cents | enough |
| 32 | guitar harmonics | none | none, rightly: a finger cannot move a harmonic |

### Basses (33 to 40)

| # | Instrument | Has today | Verdict |
|---|---|---|---|
| 33 | acoustic bass, plucked | 11.5 cents at 4.25 Hz from 0.25 s | enough |
| 34 | electric bass, finger | none | try: a small push on a long held note in a ballad only |
| 35 | pick bass | none | none, rightly |
| 36 | fretless bass | 10 cents at 4.6 to 5.4 Hz; a chorus, off | enough |
| 37, 38 | slap basses | none | none, rightly |
| 39, 40 | synth basses | the LFO by the director's cue | check: a bass wants little or no pitch vibrato; its filter is its expression |

### Strings (41 to 48)

| # | Instrument | Has today | Verdict |
|---|---|---|---|
| 41, 42, 43 | violin, viola, cello | the finger: 12, 12, 10 cents at 6.5, 6.1, 6.0 Hz | enough. Try: the upper resonances for a violin alone, for the vibrato's shimmer |
| 44 | contrabass, bowed | **own depth 0** | try: its own, slow (4.25 Hz is already its rate) and narrow |
| 45 | tremolo strings | the bow shaken, 13 a second | enough |
| 46 | pizzicato strings | none found | check; try: the finger still rocking under a long plucked note |
| 47 | harp | none | none, rightly |
| 48 | timpani | the roll | enough |

### Ensembles (49 to 56)

| # | Instrument | Has today | Verdict |
|---|---|---|---|
| 49, 50 | strings, slow strings | every seat its own rate, depth, start | enough |
| 51, 52 | synth strings 1, 2 | two cores 12 and 20 cents apart, the chorus, the LFO | try: the ensemble effect, which the code has and no patch turns on: it is this instrument's sound |
| 53, 54 | choir aahs, voice oohs | every singer its own: 5.3 Hz, 35 cents | enough. Try: the last chord of a small group together (section 7) |
| 55 | synth voice | the chorus, the LFO | enough |
| 56 | orchestra hit | none | none, rightly |

### Brass (57 to 64)

| # | Instrument | Has today | Verdict |
|---|---|---|---|
| 57 | trumpet | the breath pulsed 5 % | try: a share from the lips (pitch), as the reeds have a jaw share; in jazz late in the note |
| 58 | trombone | the same | try: the slide: pitch both ways, smooth; the model has the slide |
| 59 | tuba | the same; none in a section | enough |
| 60 | muted trumpet | the same | enough; straight with a little at the end suits it |
| 61 | horn | the same depth as a trumpet | check: the code's own remark is that "a horn player seldom uses it"; a smaller share |
| 62 | brass section | rationed: the lead half, the others a fifth or none | enough |
| 63, 64 | synth brass 1, 2 | the LFO after 0.35 s; cores 6 cents apart on 1 | enough |

### Reeds (65 to 72)

| # | Instrument | Has today | Verdict |
|---|---|---|---|
| 65 to 68 | saxophones | the jaw: pitch | enough. Try: by style (section 8): wide, slow and late in a ballad |
| 69, 70 | oboe, English horn | the breath, half the others' | enough |
| 71 | bassoon | the breath | enough |
| 72 | clarinet | none | rightly in classical. Try: a jaw vibrato when the piece is jazz or klezmer |

### Pipes (73 to 80)

| # | Instrument | Has today | Verdict |
|---|---|---|---|
| 73, 74 | piccolo, flute | the breath; the throat as an option, off | enough |
| 75 | recorder | the breath | try: in a Baroque reading the finger's vibrato on a long note: a hole shaded, flat only |
| 76 | pan flute | breath, hand or throat, chosen for each note | enough: the richest of all |
| 77 | blown bottle | the breath | enough |
| 78 | shakuhachi | the head (2026-12-03: 60 % of the cue, the edge covered more and back, flat of the lips' place; `PJ_SHAKU_HEAD`, `PJ_SHAKU_HEADK`), the breath the rest | the head's shake: the chin moves, pitch and tone go flat and back, slow and wide. The pan flute's hand is the same mechanism. To be heard |
| 79 | whistle (tin) | the breath | try: the finger's vibrato on long notes, as the recorder's |
| 80 | ocarina | the breath, which on a vessel moves the pitch well | enough |

### Synth leads and pads (81 to 96)

| # | Instrument | Has today | Verdict |
|---|---|---|---|
| 81 | square | the pulse's width moved; the LFO | enough |
| 82, 84 | saw, chiff | the LFO | enough |
| 83 | calliope | a slow 4 cent wobble (the steam's pressure); the LFO | enough |
| 85 | charang | cores 7 cents apart; the LFO | enough |
| 86 | voice | the lead singer | enough |
| 87 | fifths | the LFO | enough |
| 88 | bass + lead | oscillators 2 cents apart, the wave's shape moved, the echo's wheel | enough |
| 89, 90, 91, 94 | new age, warm, polysynth, metallic pads | the chorus; warm's cores 8 cents apart; polysynth's pulse width | check: every chord note also gets the director's LFO, each voice its own. A pad's chorus may be vibrato enough |
| 92 | choir pad | three singers a key, drifting | enough |
| 93 | bowed pad | none | try: the bow's pressure wandering slowly: tone, not pitch |
| 95 | halo pad | chorus, echo, wandering formants, its own vibrato | enough |
| 96 | sweep pad | the phaser; cores 10 cents apart | enough |

### Synth effects (97 to 104)

| # | Instrument | Has today | Verdict |
|---|---|---|---|
| 97 | rain | the bowls' doublets beating | enough |
| 98 | soundtrack | three strings beating in a steady wind | enough. Try: gusts, slowly |
| 99 | crystal | none | try: doublets, as the rain's bowls |
| 100, 101 | atmosphere, brightness | strings and arcs beating | enough |
| 102 | goblins | the flame's own flicker, 5 to 9 Hz, in the upper partials; the pipe warming into tune | enough |
| 103 | echoes | the tape's wow and flutter | enough |
| 104 | sci-fi | a falling pitch; the ping's filter wobbled | enough |

### Ethnic (105 to 112)

| # | Instrument | Has today | Verdict |
|---|---|---|---|
| 105 | sitar | bends from the wheel only | try: the pulled string's slow swing on long notes, one way, wide: the instrument's main ornament, and the guitar's push made larger |
| 106 | banjo | none | none, rightly |
| 107 | shamisen | none | none, rightly; slides matter more |
| 108 | koto | presses, planned | try: the press repeated after the pluck on a long note at a phrase's end |
| 109 | kalimba | none | try: a finger over the box's hole, opening and closing: a wah on a ringing note |
| 110 | bagpipe | none | none, rightly: the bag holds the pressure |
| 111 | fiddle | 20 cents at 5.5 Hz on every note | check: wider than the violin's 12; a folk fiddler uses less, on long notes |
| 112 | shehnai | breath and a little jaw | enough. Try: the slides the Arabic winds have |

### Percussive and sound effects (113 to 128)

| # | Instrument | Has today | Verdict |
|---|---|---|---|
| 113, 114, 116 | tinkle bell, agogo, woodblock | none; the agogo's doublets a roughness | none, rightly |
| 115 | steel drums | doublets; the note's energy flowing to its octave | try: long notes rolled, as a pan player holds them |
| 117, 118, 119 | taiko, melodic tom, synth drum | the pitch falling after the stroke | enough |
| 120 | reverse cymbal | none | none, rightly |
| 121 to 128 | the sound effects | their own physics (a bird's syrinx sweeps, a ringer's 20 Hz, waves) | none, rightly |

## 7. Together or apart: synchronised vibrato

**Today everything is apart on purpose.** Every player, seat and synth voice has its own rate,
depth and phase; a synth voice's LFO runs free and is never reset. That is the section's
warmth, and the right default.

**What is already in time:**

- The lead echo's wheel: two turns a quarter note, the pitch true on the beat.
- The vibraphone's motor in a band: on the eighths.
- The tone-wheel scanner follows the mains, the rotary its motors: in no musical time, rightly.

**To try, each a special case and not a default:**

| What | Where | How |
|---|---|---|
| The rate near the beat | a singer's or a wind's long note before a moving passage | the rate nudged, by a few per cent at most, to a subdivision of the tempo, so the note ends at a cycle's end with the pitch true. The director's rate cue carries it |
| Two lead singers meeting (built 2026-12-01, `VibratoWheel.md` 5.4) | on some notes held together both are drawn to one shared wheel | `PJ_SINGER_MEET` |
| Two soloists matched | a line in octaves or thirds, at a phrase's end | the second takes the first's rate over the last note. Two singers locking, wanted by the owner on 2026-12-01: `VibratoWheel.md` section 7 |
| A small group as one | the held last chord of a few singers in close harmony | rate and phase shared, so the chord swells as one voice; a full choir stays apart |
| A section's pulse | written as an effect only | never by itself |
| Tremolo in time | the tine piano's and the electric grand's tremolo, an amplifier's, in pop | the rate set to the song's eighths or triplets, as the vibraphone's already is |
| A pad's LFO | pop | three choices for a patch: free (today), from the key (a chord struck together moves together), from the song's clock |

## 8. Speed as feel

**The note's claim:** a slower vibrato (3.5 to 5 Hz against the classical 5.5 to 7) reads as
relaxed, if three things go with it:

1. **A late start:** the note enters straight and blooms about half-way.
2. **A shallow depth,** or a gentle dip below the pitch.
3. **A smooth turn:** no jerks, little change of level.

And when it does not: slow and wide is a wobble (age, fatigue); slow on a high violin or soprano
note is strain.

**What the code has:**

| | Today |
|---|---|
| Rates | violin 6.5, viola 6.1, cello 6.0, bass 4.25; winds 5.0; choir 5.3; singer 5.4; guitars 5.0 to 6.2; fretless 4.6 to 5.4 Hz |
| The director's rate | 1, a little quicker in a Romantic reading (+0.04) and on an accent (+0.03) |
| Slower on purpose | only the Arabic shake after a slide (x 0.85) |
| Late on purpose | the jazz guitar (45 % in), a man scatting (about half-way, four times in five), a solo line's long last note (45 % in) |
| Starting slow | one note in ten on winds, strings and synths; four in ten for the singer |

So the late start exists in three places, and the speed is never set by feel.

**To try:**

- **The rate from the feel.** Where the piece or the section is laid back (a ballad; the
  pocket leaning behind the beat), the rate a tenth or so slower, the start later, the depth no
  wider. Where it is urgent (a climax, a fast piece), a little quicker.
- **Never slow and wide together.** Under about 4.5 Hz the depth is held down.
- **Not slow at the top.** The highest notes of a violin or a soprano keep their rate.
- **A dip, not a swing,** for the relaxed singer and saxophone: the vibrato's centre a little
  under the note. Today the singers swing evenly and the guitars only rise.
- **The director's delay obeyed by the winds** (section 4): without it "enter straight, bloom
  half-way" cannot be asked of a flute or a trumpet at all.

## 9. Where to begin

By how much is missing, and how sure the case is:

1. **The bowed contrabass has no vibrato of its own.**
2. **The winds, brass and synths do not hear the director's delay.** Sections 7 and 8 both
   need it.
3. **Brass:** the lips' share and the trombone's slide.
4. **The shakuhachi's head** and **the sitar's pull:** each instrument's main ornament, and
   each has its mechanism in the code already (the pan flute's hand, the guitar's push).
5. **The nylon guitar's own kind,** along the string.
6. **The clarinet by style.**
7. **Synth strings through the ensemble effect** that is there unused.
8. **Rolls** for marimba, xylophone, steel drums and dulcimer.
9. **The speed from the feel** (section 8), then the special cases of section 7.
10. **To check by ear:** the pads' LFO on chords, the fiddle's 20 cents, the horn's share.

## 10. An architecture for vibrato (a proposal, 2026-11-30)

The owner asked what the ideal software architecture for vibrato would be. This is a design to
argue with, not a decision. It follows from sections 1 to 9: what is scattered today, and what
the proposals there would need.

**Carried further in `VibratoWheel.md`** (the same day): the requirements collected, and the
oscillator of 10.4 designed in full as a wheel with a body, a bloom, a cam and a sync, checked
on a prototype. Where the two differ, that document is the later one.

### 10.1 What is wrong with today's shape

| Today | Consequence |
|---|---|
| One number, `vibDepth_`, means a share of lung pressure on a wind, 230 cents x it on a bass, 400 on the fiddle, 2 semitones on a synth | "the same depth" is not the same anywhere; nothing can be asked for in cents |
| The oscillator is written seven times: the phasor twice, four plain sines, the guitars' push | a new idea (a late bloom, a slower rate, a sync) has to be built seven times |
| The onset lives inside the oscillator (0.3 s, random) | the director's delay cannot reach it |
| Who decides is settled in each player: guitars and the choir ignore the cue | no single place knows what vibrato a note got, or why |
| The kind (breath, jaw, finger) is wired into each player's render loop | a second kind for one instrument (lips for brass, a slide) is a rewrite |
| Nothing is reported back | the tuning ear, a duet partner and the piece's picture cannot know a note is wavering |

### 10.2 Four layers

    1. Intent     what is wanted, in the ear's units         one per note
    2. Oscillator when and which way the wave goes now       one class, an instance per player
    3. Gesture    what the player's body does about it       per instrument: its channels
    4. Report     what was actually done                     back to the band

Each layer knows nothing of the one below it. The physics is untouched: vibrato reaches an
instrument only as a player's gesture on its controls, never as a shift of its output.

### 10.3 Intent: a plan for the note

In units a listener would use. Not "how much pressure", but "how wide, how fast, from when".

    struct VibratoPlan {
      double cents = 0;        // the pitch's swing each way at its fullest (0: straight)
      double dB = 0;           // the level's swing at its fullest
      double hz = 5.5;         // the rate at its fullest
      double from = 0.3;       // s into the note, or a share of it: where it begins
      double rise = 0.4;       // s to come in
      double hzFrom = 1;       // the rate at its start, x hz (under 1: it quickens)
      double tail = 0;         // -1 dying out at the end .. 0 held .. +1 widening into the end
      double centre = 0;       // -1 all below the note .. 0 around it .. +1 all above
      double kind[kKinds];     // shares wished: breath, lips or jaw, throat, finger, push, slide, hand
      double wander = 1;       // 0 a machine .. 1 a person
      SyncTo sync;             // nothing; a beat's subdivision; another player's oscillator
      double couple = 0;       // how strongly (10.4)
    };

Today's cue has three of these (a depth, a delay, a rate). The rest are what sections 7 and 8
could not ask for: the tail, the centre, the quickening, the sync, the kind.

**Who writes it, in a fixed order, each allowed to narrow the one before:**

1. **The file.** Its own wheel or bend that already wavers stands; nothing is added on top.
2. **The director.** Whether, how wide, when and how fast: by style, by the note's place, by
   the return it belongs to, by the harmony, by the feel.
3. **The instrument's habit** (10.5): what it can do and likes to do. It may refuse: an open
   string, a harmonic, a short note, a chord's inner voice.
4. **The seat.** This player's own rate, width, start and phase.
5. **The hands on the controls,** live.

One function resolves them and can say why: "bar 12, the long A: 14 cents from half-way, slow:
a ballad's last note".

### 10.4 The oscillator: one, with a coupling term

One class in place of the seven. It keeps what the breathing phasor does well (a rotating
number of length one, so its speed can change without a jump; speed and depth wandering) and
takes its onset, tail and rate from the plan.

Its phase obeys

    d(phase)/dt = 2 pi x rate x (1 + wander) + couple x sin(target - phase)

The last term is the whole of section 7:

| couple | target | It is |
|---|---|---|
| 0 | | free, as every player today |
| small | the song's beat, subdivided | a rate that leans to the tempo and arrives with the pitch true |
| small, rising at a phrase's end | a partner's phase | two soloists matching into the last note |
| large | one shared phase | a close-harmony chord swelling as one |
| large | the song's clock | a pad's or a tremolo's pulse in time |

Players coupled weakly drift in and out of step, as people do. No special code for any case.

**Wave shapes are a setting, not a class:** a sine; the guitars' one-way push; any centre
between "all below" and "all above".

**What does not go in:** the organ's tremulant, the scanner, the rotary speaker, a tape's
wobble. Those are machines with their own physics. They may read the same clock.

### 10.5 The gesture: channels each instrument declares

An instrument lists the ways its player can waver, and for each how the body's motion becomes
sound:

    struct VibratoChannel {
      Kind kind;               // breath, lips, jaw, throat, finger, push, slide, hand, bow, control voltage
      double centsPer;         // pitch moved by one unit of the gesture, at this note
      double dBPer;            // level moved by it
      double reach;            // the most the body allows
      double oneWay;           // 0 both ways .. 1 only up (a push) or only down (a covered rim)
    };
    struct VibratoHabit {
      VibratoChannel ch[kMaxChannels];
      double hz, cents;        // its natural rate and width
      double fromS, riseS;     // its natural start
      double widerUp;          // how the width grows up the instrument
      // and its refusals: open strings, harmonics, the lowest string, ...
    };

- **The plan's cents and dB are met by solving for the gestures.** Twelve cents "mostly from
  the jaw" becomes so much lip force. A breath vibrato asked for 12 cents on a flute answers
  honestly that it can give 2 cents and 1.5 dB.
- **`centsPer` and `dBPer` are measured,** note by note, by the calibration that already
  measures each instrument's notes. They are not guessed.
- **A new kind is a new row,** not a new render loop: the trombone's slide, the brass's lips,
  the shakuhachi's head, the sitar's pull.
- Today's scattered constants move here: each reed's breath-or-jaw number and scale, the bowed
  instruments' own widths and rate factors, the guitars' ease by string and fret.

### 10.6 The report

What the player did goes back to the band's registry of sounding notes: the centre pitch, the
width, the rate, the phase.

- **The tuning ear** tunes to the centre and does not chase the wave.
- **A partner** can couple to it (10.4).
- **The piece's picture** knows the note is wavering: vibrato blurs roughness (`Director.md`,
  part G).
- **The long note's shape** already asks whether the vibrato is in; it asks here.
- **The director's summary** can print what was done: how many notes, how many late, how many
  refused and why.

### 10.7 Principles

1. **Intent in the ear's units, gesture in the body's, a measured map between.**
2. **One oscillator, many channels.**
3. **Decided once, in one place, with its reason.**
4. **The physics is never bypassed.**
5. **Straight is a decision too.** No vibrato is a plan with a reason, not a default that
   happened.
6. **Every number per instrument chosen on its own merit** and checked by a measurement: ask
   for a plan, render the note, read back cents, dB, rate and start.
7. **Randomness from `Rng`,** seeded by seat and note, so a piece renders the same twice.

### 10.8 A way there, each step small

| Step | Changes the sound? |
|---|---|
| 1. The one oscillator, the seven moved onto it with their present settings | no: checked note against note |
| 2. The plan as a struct filled from today's cue; the onset taken from it | only where the director's delay now arrives: the winds, brass and synths |
| 3. The habits as tables; the scattered constants moved | no |
| 4. `centsPer` and `dBPer` measured; widths asked in cents | where an instrument was far from what was meant |
| 5. The report to the band; the ear tunes to the centre | slightly, on held vibrato notes |
| 6. The tail, the centre, the quickening | new |
| 7. The coupling term | new, special cases only |
| 8. New channels, instrument by instrument (section 9's list) | new |

Steps 1 to 3 are housekeeping that makes 6 to 8 cheap. Step 2 alone fixes the oldest finding of
this catalogue.

### 10.9 To decide

- **Cents or the player's own measure as the unit of asking.** Cents make instruments
  comparable. But a flute's vibrato is not a pitch vibrato at all, so the plan carries both
  cents and dB; whether that pair is enough for timbre-only kinds (a hand over a hole) is open.
- **How much the instrument may refuse.** A player that overrides the director is today's
  guitars; one that cannot is a machine.
- **Whether the synth voice shares the oscillator.** Its LFO is a circuit, not a person. It
  could be a channel like the others, or stay a machine as the tremulant does.
- **Where the beginning is counted from.** `Lines.md` 5.2: when a vibrato begins, and whether,
  belongs with the level's course inside the note, so `from` is best given as a place on that
  course (where the growth stops, the swell's peak) and the two planned together.
