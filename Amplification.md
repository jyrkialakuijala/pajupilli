# Amplification: the electric instruments

Which General MIDI instruments are heard through an amplifier, a loudspeaker or a direct line,
what pajupilli builds for each today, and what the chain does stage by stage. Read from the
sources and the research notes on 2026-11-30, then checked against the web the same day.
Nothing was rendered, measured or listened to for this document.

Every statement carries its origin: **[C]** read from the code (the defaults; `src/` unless
said), **[N]** from the project's research notes (`research/*.md`, which carry their own
sources), **[W1]** to **[W14]** from the web research for this document (section 8 says which
pages were read and which only seen in a search summary), **[calc]** computed here.

Left out: effects that belong to the mix (chorus, phaser, echo: `Vibrato.md`), the singers'
microphones, and how the instruments are played.

## 1. What an amplifier is for

An electric instrument alone makes almost no sound. Its amplifier and speaker are its body.
They make the sound, colour it (a guitar speaker passes about 75 Hz to 5 kHz [N]), give way
under a loud note (compression first, then distortion), hold a decaying note up, and add what
was not played: hiss, hum, the ring of a shaken valve. A recording has three ways out:

| Way | What is heard | Used for [N] |
|---|---|---|
| Amplifier, speaker, close microphone | all of the above, and the microphone's own colour | guitars always; bass in rock |
| Direct (a DI box or a line input) | the pickup and its load only: full range, clean, no air | bass in soul and jazz, keyboards, synths |
| Both, blended | the direct line for the low end and the attack, the amplifier for grit and body | bass since the 1970s; electric pianos in rock |

## 2. The General MIDI programs

### 2.1 Always amplified: instruments with pickups

| # | GM name | Played by | The source [C] | The chain today [C] | The choice, the knobs |
|---|---|---|---|---|---|
| 3 | Electric Grand Piano | `electric-grand` | a piezo element under each key, 88 on one bus | its own circuit only: a 3.4 Hz input high-pass, three tone controls, a brilliance switch, a light-and-cell tremolo per side; straight out in stereo. No amplifier, no speaker | fixed; `PJ_CP_*` |
| 5 | Electric Piano 1 | `electric-piano-1` | a coil per tine; the harp 0.65 H, 1.4 kOhm | five outputs: its built-in preamp direct (stereo tremolo); the whole built-in amplifier with a closed 4x12; the passive piano direct through its 10 kOhm pot; the passive piano into the clean valve combo, miked, with 30 % of the direct line under it; two rotary cabinets | by style (section 5); `PJ_TINEPIANO_OUT` 0 to 4 |
| 6 | Electric Piano 2 | `electric-piano-2` | a six-operator FM synth's line out | direct (the default, always); or the same combo with 30 % of the line; or the same rotary pair | only when asked: `PJ_FMPIANO_OUT` 2, 3, 4 |
| 8 | Clavi | `clavi` | two magnetic pickups, a four-way selector | its own preamp: a 1:15 step-up transformer, two stages, four tone switches, a soft clip at 1.14 V; then a wah or an envelope filter. No amplifier, no speaker | the player's; `PJ_CLAV_*` |
| 17, 18, 19 | Drawbar, Percussive, Rock Organ | `drawbar-organ`, `percussive-organ`, `rock-organ` | 91 tone wheels, a pickup each; the console's valve preamp and expression pedal (about 35 dB) | up to four rotary cabinets (four by default): each a valve amplifier, an 800 Hz crossover, a turning horn and drum; heard in the room by rays in six directions, or by a close pair | the rock organ's amplifier driven 5.0 against 1.2; `PJ_ROTARY_COUNT`, `PJ_ROTARY_MICS=close`, `PJ_TONEWHEEL_ROTARY=off` (dry) |
| 27 | Electric Guitar (jazz) | `jazz-guitar` | a neck humbucker (4.4 H) in an archtop's top; the tone pot at 45 kOhm with 22 nF; 600 pF of cable | a clean solid-state amplifier with an active EQ, a closed 1x15 as filters, then an engineer's strip (a presence band at 3.4 kHz, +2 dB, opened 0.8 dB per dB by the touch; a 2:1 compressor). The guitar's own acoustic sound about 20 dB under | fixed; `PJ_JAZZ_*` |
| 28 | Electric Guitar (clean) | `clean-guitar` | three single coils (2.2 H, 6.5 kOhm, 110 pF each), middle and neck together; 470 pF; 1 MOhm | a clean valve 2x12 combo: two triode stages, a three-knob tone stack, a push-pull power stage, the open-back 2x12 as filters | fixed; `PJ_AMP_*`, `PJ_EGTR_*` |
| 29 | Electric Guitar (muted) | `muted-guitar` | the same guitar, bridge and middle | a compressor pedal (4:1 above 50 mV), then the same combo | `PJ_AMP_COMP`, `PJ_AMP_COMPAT` |
| 30 | Overdriven Guitar | `overdriven-guitar` | a twin-humbucker solid body, the bridge pickup (8.0 H), 500 kOhm pots | a compressor pedal (2.5:1 above 0.2 V), a British valve stack at crunch, a closed 4x12 of 25 W speakers as filters; the stages at 4 x 48 kHz. A part read as a riff (here and on 31): bare fingers into a 100 W British valve head behind a half-open wah and a fast compressor, close and dry | the riff by the reading of the part; `PJ_AMP_GAIN`, `PJ_AMP_MASTER`, `PJ_WAH_*` |
| 31 | Distortion Guitar | `distortion-guitar` | the same guitar | a high-gain valve head (four stages in a row), a gate keyed by the guitar itself, a closed 4x12 of 60 W speakers with a close dynamic microphone; hiss and hum at the input; 2 x 48 kHz with antialiased curves. A mid-hump overdrive pedal in front, off | `PJ_AMP_GATE`, `PJ_AMP_HISS`, `PJ_AMP_HUM`, `PJ_AMP_TS` |
| 32 | Guitar Harmonics | `guitar-harmonics` | the clean guitar, the middle coil alone | the clean combo of 28 | fixed |
| 34 | Electric Bass (finger) | `electric-bass` | two single coils in parallel (3.2 and 3.35 H), 700 pF | a splitter: an active direct box and a 300 W valve bass stack (its full-range channel) into a sealed 8x10, the speakers physical, miked close; the two blended; an optical compressor at 3:1 | the direct share by style; `PJ_BAMP_*` |
| 35 | Electric Bass (pick) | `pick-bass` | one split coil (6.4 H) | the same stack and 8x10, on its bright channel outside jazz, at 4 x 48 kHz; a FET compressor at 4:1 | the same |
| 36 | Fretless Bass | `fretless-bass` | the two-pickup bass without frets, the bridge pickup favoured | a direct box and a 30 W valve bass amplifier with a ported 1x15, both pushed 3 dB at 800 Hz; an optical compressor at 3:1; a chorus if asked | the same share; `PJ_FRETLESS_BLEND`, `PJ_FRETLESS_MIDDB` |
| 37 | Slap Bass 1 | `slap-bass-1` | the two-pickup bass, passive | a direct line with a scoop (+4 dB at 35 Hz, -6 at 380 Hz, +4 at 10 kHz), a clean solid-state head into a ported 4x10 with a horn; a FET compressor at 4:1 | the same share |
| 38 | Slap Bass 2 | `slap-bass-2` | the same bass with a buffer and two shelves on board (+4 dB at 50 Hz and at 4 kHz) | as 37; the compressor's attack slower (1.5 ms) | the same share; `PJ_SLAP2_*` |

In a jazz trio's file (a piano and an upright) program 36 is the upright, not a fretless [C].
`PJ_EGTR_DI=1` and `PJ_EBASS_DI=1` give the bare pickups, for looking at the instrument alone.

### 2.2 Electronic instruments: a line and nothing else

These are circuits; their sound exists only at an output jack. All are played by the analog
synth voice of `src/lead.cc` and go into the room as they are: no amplifier, no speaker [C].

| # | GM names | What stands at the output today [C] |
|---|---|---|
| 39, 40 | Synth Bass 1, 2 | the voice's amplifier stage; the bass family's smaller room, so the low end stays clear |
| 51, 52, 55 | Synth Strings 1, 2; Synth Voice | a bucket-brigade chorus after the amplifier stage |
| 63, 64 | Synth Brass 1, 2 | the amplifier stage |
| 81 to 85, 87, 88 | the leads: square, saw, calliope, chiff, charang, fifths, bass and lead | the amplifier stage; the charang a diode overdrive and a mid notch inside the voice; the studio's echo on a lead outside jazz (`PJ_LEAD_ECHO`) |
| 89 to 91, 93 to 96, 99 | the pads and the crystal | a chorus on most; the warm pad an output transformer whose core saturates on low notes |
| 118, 119 | Melodic Tom, Synth Drum | the amplifier stage; a gated room |

Programs 86 and 92 are sung. The effect programs 97 to 104 are machines of their own (a
tuning-fork keyboard into a tape echo, singing arcs, a wavefolder); they were not read here.

### 2.3 Sometimes, by style: acoustic instruments that are often amplified

| # | GM name | In the code today [C] | On stage and on record [W] |
|---|---|---|---|
| 33 | Acoustic Bass | microphones and a pickup under the bridge's bass foot, mixed 0.25 far, 0.42 at the f-hole, 0.08 at the top, 0.33 pickup (bowed: 0.55 far, 0.3, 0.15 pickup). The pickup is the foot's bare velocity: no load, no preamp, no amplifier | a piezo pickup into a preamp of very high input resistance, then an amplifier or a direct box [W8, W10] |
| 23 | Harmonica | acoustic: cupped hands, the room | in blues a small microphone cupped in the hands into a valve amplifier, its output high enough to overload it [W11] |
| 25, 26 | Acoustic Guitar (nylon, steel) | acoustic: at the microphones | a piezo pickup and a direct box on stage [W8] |

### 2.4 Where it does not apply

Acoustic pianos, the harpsichord, chromatic percussion (the vibraphone's motor turns fans, not
a speaker), church and reed organs, the accordion and bandoneon, bowed strings, harp, timpani,
ensembles and choirs, brass, reeds, pipes, the plucked and struck instruments of 105 to 117,
and the sound effects. All are heard through the room's microphones only.

## 3. The chain, stage by stage

### 3.1 The source

| Kind | Where | What it gives [C] |
|---|---|---|
| Coil and magnet at a string | guitars, basses, clavi | the string's velocity towards the magnet at one place: a comb over the overtones (bridge pickup: first notch at the 13th to 16th; neck: at the 4th). The field grows as the string nears: a hard pluck adds an even harmonic. On the single-coil guitar 0.15 to 0.25 V peaks a note, about 0.5 V a hard strum |
| Coil and magnet at a tine | electric piano 1 | the flux a bell-shaped curve of the tip's height: soft notes near sines, hard ones bark |
| Piezo under a bridge | electric grand; the upright's pickup | force or velocity at the bridge: all overtones, no comb |
| Tone wheel and coil | organs | one wheel a pitch, all geared to one shaft, each with its own flaws |
| Coil in a top that moves | jazz guitar | the body too: the pickup rides at 0.4 of the bridge's motion (a floating one at 0); the body 30 to 40 dB under the string [N] |
| Line | FM piano, synths | volts from a low impedance |

### 3.2 Cable and input

- **Code [C].** The amplifier solves the coil, the cable, the pots and its own input as one
  network (`GuitarAmp::connect`; the jazz guitar's tone control exactly). Cables: 470 pF for the
  guitars, 600 pF jazz, 700 pF bass, 20 pF of wiring behind the active bass's buffer. Inputs:
  1 MOhm; 0.9 MOhm where an active direct box and an amplifier share a splitter.
- **The coil and the cable resonate.** From the code's values [calc, pots and winding resistance
  ignored]: the clean guitar's two coils together (1.1 H, 690 pF) at 5.8 kHz; the hot bridge
  humbucker (8.0 H, 620 pF) at 2.3 kHz. The load sets the peak's height, not its pitch: 1 MOhm
  lets it ring, 100 kOhm flattens it [N].
- **Basses [N].** 1 MOhm against 10 MOhm is under 0.5 dB anywhere: the bass's own pots set the
  damping. A passive transformer box (140 kOhm) takes the split coil's peak away. A 10 kOhm line
  input costs the split coil 6 dB at 1 kHz: the classic mistake.
- **Tine piano.** Passive, through its 10 kOhm pot, it rolls off from 2.8 kHz [calc: (1.4 kOhm +
  10 kOhm) / (2 pi x 0.65 H)]; into its own preamp's 27 kOhm, near 5 kHz [C].
- **Research.** A typical cable is about 100 pF a metre [W6]: 470 to 700 pF are cables of 5 to
  7 m [calc]. A passive direct box is a step-down transformer of 10:1 to 20:1: at 10:1 a
  1.5 kOhm microphone input looks like 150 kOhm to the instrument; active ones are above 1 MOhm,
  made for weak sources such as tine pianos and passive basses [W8]. A piezo is a small
  capacitor, and the input's resistance makes a high-pass with it: 1 nF into 1 MOhm cuts below
  159 Hz, into 10 MOhm below 16 Hz [calc]; a 200 pF element needs 20 MOhm to reach 40 Hz [W10].

### 3.3 Pedals and the preamp

- **Pedals [C].** A compressor (4:1 on 29, 2.5:1 on 30; 3 ms to clamp, 0.2 s to let go), a
  faster one (1 ms, 60 ms) on the riff. A wah left standing: 900 Hz, Q 4, +8 dB. A mid-hump
  overdrive (off): the clean signal plus its part above 720 Hz, amplified about 12 times and
  clipped by two diodes. A gate on the high-gain head: it listens before the amplifier (2 mV),
  holds 15 ms, fades over 80 ms, and closes at once on a note that falls 20 dB quickly.
- **A triode stage [C].** Nearly straight until its grid conducts (+1.4 V from its bias), cut off
  more softly below (-2.8 V), a little steeper upwards: an even harmonic. Round it a coupling
  capacitor (a high-pass), stray capacitance (a low-pass), a partly bypassed cathode (a bass
  shelf). Up to five in a row. A cold stage (biased near cut-off) clips one half early: the
  crunch stack's second, the high-gain head's third.
- **Bloom and blocking [C].** A grid driven past conduction charges its coupling capacitor in
  0.9 ms; the bias slides cold and returns over 22 ms. A larger capacitor returns later [W1].
- **What is kept out of the stages makes an amplifier tight [C].** Coupling corners: 18 and
  22 Hz in the clean combo; 10, 15, 30 and 72 Hz along the high-gain head; 2 to 16 Hz in the
  bass heads, where the low E's 41 Hz must stay whole and the stages swing two to four times
  as far.
- **The bass stack's two channels [C]:** bright (a 145 Hz high-pass at the jack, then the tone
  network) for the pick bass outside jazz; normal (full range, no tone network) for the rest.
- **Solid-state preamps [C]** are one straight stage with more swing than a pickup can fill.
- **Aliasing [C].** Driven stages run at 4 x 48 kHz, or at 2 x with each curve averaged over the
  sample (a held A5's aliases at -79 dB). The clean presets run at 1 x.
- **Noise and microphony [C].** Hiss (8 uV rms) and hum (250 uV peak, 50 Hz) on the high-gain head
  only. On the valve bass heads the first valve rings with the cones' sound (1.7, 3.3, 5.1 kHz).

### 3.4 The tone controls

| Kind | In the code [C] | Character |
|---|---|---|
| Passive three-knob stack | exact from its parts (Yeh and Smith 2006); after the first stage (clean combo), after the second (crunch), after all stages (high gain) | a scoop near 400 Hz that no setting removes: 10 to 12 dB under 60 Hz and 3 kHz even at jazz settings [N]. Before the clipping it shapes what clips, after it what is heard |
| James network (two knobs) | exact: the circuit solved at eight points, two biquads; a separate mid at 800 Hz, +3 dB | flat at noon, 22 to 23 dB of loss |
| Active EQ | fixed filters: the jazz amplifier +3 dB under 150 Hz, +2 at 500 Hz, -2 above 2.5 kHz | no scoop: the jazz amplifier's "fat middle" [N] |

### 3.5 The power stage

- **Code [C].** One symmetric soft limiter (push-pull: odd harmonics) with a harder or a softer
  knee, at a limit set per preset. The limit falls as the supply sags under a loud passage,
  over 0.1 s: by nothing on the solid-state heads, 8 % with a silicon rectifier (the 100 W
  British head, the bass stack), 15 % by default, 20 % on a cathode-biased quartet (the 30 W
  combo), 25 % with a valve rectifier (the 30 W bass amplifier). Presence (+2 or +3 dB above
  3 kHz) and resonance (+4 dB at 100 Hz) are fixed filters after the stage.
- **Elsewhere [C].** The rotary's amplifier is a soft clip leaning to one side, with the same
  sag. The tine piano's own clips softly against rails that fall up to 25 % in 50 ms.
- **Research: sag has three seats:** the rectifier (a series resistor of about 100 Ohm imitates
  a valve one), the mains transformer's winding (50 to 300 Ohm), the output transformer's
  primary (80 to 200 Ohm). It exists only in class AB. Cathode bias compresses by itself, with
  the time constant of its resistor and capacitor [W1]; the code has it only as a deeper sag.
- **Research: feedback.** A guitar amplifier feeds 6 to 10 dB back from the speaker winding.
  That lowers its output impedance, flattens the response and tightens the low end. The
  presence knob takes feedback away from the highs, so its most is the amount of feedback. When
  the stage clips the loop has no gain left: clean turns to distorted abruptly [W2]. By that
  reasoning presence and damping go at the same moment (an inference). In the code they stay.

### 3.6 The output transformer

- **Code [C].** Only the two valve bass heads have one (`src/bassspeaker.h`): small, a 3 or
  4 Hz high-pass; near saturation the magnetising current grows steeply and a loud low note's
  peaks are pulled down: a soft, bass-only compression, on the stack near full power at 35 Hz.
  The warm pad has a small one. The guitar amplifiers, the rotary's and the tine piano's: none.
- **Notes [N].** In a listening test of a modelled guitar output transformer, linear against
  nonlinear was told apart 32 times of 60 (36 needed). The rotary's saturation is planned only.

### 3.7 The speaker and its cabinet

**Code, physical [C]** (the three bass cabinets, `src/bassspeaker.h`). The head is a voltage
behind its output impedance. Each driver is a coil, a motor, a cone and a suspension on the
box's air, sealed or ported. The motor weakens (to 0.7 at full travel) and the suspension
stiffens (1.5 times) as the cone goes out; the coil rests 0.5 mm off centre: even harmonics.

| Cabinet | Box | Head | Output impedance [calc: nominal / damping] | Low end, small signal |
|---|---|---|---|---|
| 8x10 | sealed, 30 l a driver | 300 W valve, 50 V peak, damping 6 | 0.67 Ohm | -2.9 dB at 58 Hz, -9.5 dB at 40 Hz |
| 1x15 | ported, 150 l, tuned to 38 Hz | 30 W valve, 22 V peak, damping 3 | 2.7 Ohm | -4 dB at 40 Hz |
| 4x10 and horn | ported, 50 l a driver, 40 Hz | 300 W solid-state, 49 V peak, damping 200 | 0.04 Ohm | -2.4 dB at 45 Hz, -4.7 dB at 40 Hz |

With level [N]: through the 8x10 alone a 41 Hz sine at a third of full voltage moves the cones
1.8 mm with 4.7 % distortion; at full voltage 5.5 mm and 23 to 30 %. In use the hardest open E
moves them 0.9 mm (fingers) or 2 mm (pick).

**Code, fixed filters [C]** (everything else): three to nine biquads from published curves.
`PJ_AMP_CAB` scales a guitar cabinet's colour as a whole.

| Cabinet | Filters |
|---|---|
| Open-back 2x12 | high-pass 80 Hz; +3.5 dB at 2.4 kHz; +3 at 3.7 kHz; -6 at 4.6 kHz; low-passes at 5.2 and 6.8 kHz |
| Closed 4x12, 25 W speakers | high-pass 72 Hz; +2 dB at 120 Hz; +4 at 1.8 kHz; +3 at 3.3 kHz; -7 at 4.2 kHz; low-passes at 4.8 and 6.2 kHz |
| Closed 4x12, 60 W speakers, miked | high-pass 80 Hz; +9 dB at 350 Hz; -10 at 900 Hz; +4 at 2.6 kHz; +10 at 3.25 kHz; low-passes at 6.5 and 7 kHz; +5.5 dB at 9.3 kHz |
| Closed 1x15 (jazz) | high-pass 85 Hz; -2 dB at 2.5 kHz; 24 dB an octave above 3.7 kHz; no break-up |
| Closed 4x12 (tine piano) | high-pass 85 Hz; +3 dB at 2.2 kHz; low-pass 5 kHz |

- **Research: the amplifier's output impedance is part of the speaker's response.** A speaker's
  impedance peaks at its resonance (a simulated 8 Ohm driver reached 50 Ohm at 46 Hz [W4]) and
  rises in the treble; an amplifier with little feedback gives more voltage there [W2, W3, W13].
- **Research: how high.** A transistor amplifier is under 1 Ohm; a valve one without feedback
  about as high as the speaker itself [W3]. Another test took 3 Ohm as typical of valve guitar
  and bass amplifiers and called 32 Ohm "not especially uncommon": a bass tone then builds up
  slowly and rings on [W4]. No primary measurement was found.
- **Research: the speaker distorts too,** mainly at high levels and low frequencies; a measured
  guitar speaker was modelled as linear filters plus a fixed curve [W5]. A 12 inch cone also
  beams its highs forward: bright on axis, dull to the side (search summaries only).

### 3.8 The microphone

- **Code [C].** The microphone is folded into the cabinet's filters: it has no position and no
  knob. Guitar: only the 60 W cabinet has one by name, a dynamic just off the dust cap; its
  +9 dB at 350 Hz and its hollow at 900 Hz are "the recording's, not the speaker's", fitted to
  a reference sample set. Bass: a kick-drum microphone 5 cm off a cone of the 8x10, a broadcast
  dynamic at 15 cm from the 1x15 (no proximity lift), one between a cone and the horn of the
  4x10. Miked, against 200 Hz, at 5 kHz: the 8x10 -20 dB, the 1x15 -23 dB, the 4x10 -1.6 dB.
- **Research.** The usual guitar microphone is a cardioid dynamic of 40 Hz to 15 kHz [W9]. A
  cone sounds different at its centre and at its edge; engineers compare the grille, 30 cm and
  90 cm; two microphones 5 cm apart at equal levels already cancel audibly [W7]. The centre is
  the brighter by 5 to 10 dB above 2 kHz [N]. A rotary cabinet is usually recorded with a pair
  on the horn about 90 degrees apart and one on the drum; closer exaggerates the swell [W12].

### 3.9 The direct line, the blend and the compressor

- **The blend [C].** The line is the pickup after its load, with a filter or two. It is
  level-matched to the microphone at 200 Hz, in the polarity that keeps more low end; an allpass
  turns its phase to the microphone's at the low end (the cabinet's high-pass turns the
  microphone's by up to half a turn near 40 Hz: unaligned, the low E would cancel).
  `PJ_BAMP_POLARITY`, `PJ_BAMP_ALIGN`, `PJ_BAMP_MICDELAY`.
- **The share [C].** The bassist's: **80 % direct in a piece read as jazz, 20 % otherwise**
  (`bassDiShare()`, `PJ_BAMP_BLEND`). The tine piano's combo has 30 % (`PJ_TINEPIANO_BLEND`).
- **The compressor [C].** An RMS detector over two 10 ms poles (it does not follow a 41 Hz
  wave). Optical (fingered and fretless, 3:1): half its reduction lets go quickly, half over a
  second after a long hold; 3 dB on a mezzo-forte line, 5 to 6 on a fortissimo one. FET (pick
  and slap, 4:1): attack 0.8 ms, release 0.15 s.
- **Research.** Engineers flip one polarity and keep the setting with more low end, or slide
  one track onto the other [N, W14]. A microphone 30 cm away, unaligned, puts its first notch
  at 574 Hz [N]. Direct boxes came from the studios of the mid-1960s [W8].

### 3.10 Into the room

- The amplifier's microphone signal is the instrument's sound: placed at the player's seat, it
  radiates as any plain source does [C].
- The bass family plays into a smaller room than the band's. The riff guitar is kept close and
  dry: 12 % to an 800 ms plate, 5 % to one echo. The jazz guitar adds the archtop's own sound [C].
- The rotary cabinets are the exception: each sends six rays, each with its own Doppler and
  beam, along the paths to the listener's pair; the room's late field gets their mean [C].
- Sustain by feedback (30 and 31) is a rule, not a loop: the held modes get back what they
  lose. A real loop through the air was tried first and squealed [N].

## 4. Where the distortion arises today

| Chain | Where [C, N] |
|---|---|
| Clean combo | nowhere to speak of: a hard strum just touches the power stage |
| Crunch stack | the cold second stage; the power stage at its edge on chords |
| 100 W British head (riff) | the power stage at its edge; a starved fuzz stage if switched in |
| High-gain head | the fourth stage (a humbucker's note 35 dB past its knee) and the cold third; the power stage nearly clean |
| Bass stack | pick: the preamp's triodes, 5 % on the hardest attack's first 100 ms, under 1 % at mezzo-forte. Fingers: 1.8 % on the hardest open E. Then the cones and the transformer on loud lows |
| Slap head, jazz amplifier | none in the electronics |
| Tine piano | into the combo: its second stage, 1.3 of its knee on a fortissimo bass chord. Its own amplifier: the soft clip against sagging rails |
| Organ | the console's valve (a second harmonic growing with level), then the rotary's amplifier: drive 1.2 clean at mezzo-forte, 5.0 the rock organ, up to 8 times more by the overdrive knob |
| Clavi | its second stage on 9 V: 1 % at 400 mV in |

## 5. How the choice is made

- **The director reads the piece [C, N].** Jazz: two of swung off-beats, time on the ride, a
  walking bass, a jazz band's instruments; or a piano with an upright. Amped (rock, funk,
  blues): not jazz, and a rock band's instruments (programs 30, 31, 19, 8, 37, 38) or a shuffle.
  A small band or a ballad: room for a rotary cabinet. `PJ_DIRECTOR_JAZZ`, `PJ_DIRECTOR_AMPED`.
- **Basses [C]:** the direct share (80 or 20 %) and the stack's channel follow it.
- **Electric piano 1 [C]:** jazz: the built-in preamp direct. Else a small band or a ballad: the
  rotary pair. Else amped: the combo. Else the preamp direct. Or by name: `-inst
  electric-piano-1:NAME` (`preamp`, `di`, `combo` and the others: `src/keysout.h`).
- **The rest [C]:** one chain a program; only the riff is chosen by the part.

## 6. What this shows

- **One module, three depths.** The preamps are circuits read from schematics. The bass
  cabinets are physics. The guitar power stage and every guitar cabinet are a curve and a set
  of filters: nothing in a guitar's speaker changes with level or with the amplifier before it.
- **The basses' direct share is one rule for five instruments.** The slap presets' own 75 and
  80 % and the fretless preset's 70 % never play: `src/ebass.cc` and `src/fretless.cc` replace
  them with 80 or 20 %. Outside jazz a slap bass is 80 % microphone, where the notes call its
  sound "DI-dominant" [N]. The comments in the code still give the presets' shares.
- **A cabinet in a room is treated as a voice.** The close microphone's colour (the +9 dB at
  350 Hz, the presence peaks) also feeds the reverberant field, and the cabinet does not beam.
  The rotary cabinets show the other way.
- **The keyboards are uneven.** The tine piano has five outputs chosen by style; the FM piano
  three, never by style; the clavi and the electric grand none. Yet the notes name a clean valve
  combo as the clavi's usual amplifier [N], and a clavi makes the director call a piece amped.
- **The band is on two mains.** The guitar amplifier's hum, the tine piano's and the synths'
  ripple are at 50 Hz (`PJ_AMP_HUMHZ`, `PJ_MAINS_HZ`; the synths' fixed). The organ console's
  ripple and the rotary's motor hum are at 120 Hz: a 60 Hz supply.
- **Among the guitar and bass amplifiers only the high-gain head has hiss and hum.**

## 7. What is missing or could be better, ranked

1. **The guitar speaker as a physical load:** an output impedance for the guitar power stages
   and a driver on its air for their cabinets, as the basses have: the resonance bump and treble
   lift of a low-feedback amplifier, the cone's compression [W2, W3, W5; asked for in N].
2. **Feedback that lets go:** presence and resonance as a loop round the power stage, fading as
   it clips [W2]. Today they are filters that stay.
3. **The direct share for slap and fretless:** decide by ear between the 80 or 20 % rule and the
   presets' own shares; then make the comments agree.
4. **A microphone with a place:** centre to edge and distance on every cabinet, the proximity
   lift following the distance [W7]. Today one cabinet has a microphone by name.
5. **The cabinet as a directional source in the room,** the microphone's colour kept out of the
   reverberant field. The brass bells' beam and the rotary's rays are there to copy.
6. **Clipping at 1 x 48 kHz:** the tine piano's combo (1.3 of a stage's knee) and the rotary's
   clip (a drive up to 5) run without oversampling. Their aliases were not measured.
7. **An amplifier for the clavi, a choice by style for the FM piano and the electric grand.**
8. **The upright's pickup as a pickup:** a piezo's capacitance against the input's resistance,
   a preamp, and by style a small amplifier [W10].
9. **Small things, each on its merit:** hiss and hum on the clean amplifiers; one mains
   frequency for the band; cathode bias as its own slow shift [W1]; class AB crossover
   distortion; a spring reverb and a tremolo in the combos; an amplified blues harmonica [W11].

## 8. Sources

**Code:** in `src/`: `midifile.cc` (`kGm`), `guitaramp`, `bassspeaker`, `ebass`, `guitar`,
`guitarinst`, `fretless`, `tinepiano`, `fmsynth`, `electricgrand`, `clavi`, `tonewheel`, `rotary`,
`lead`, `harmonica`, `bass.h`, `ensemble.cc`, `director`, `keysout.h`; and `MANUAL.md`.

**Notes:** `research/bass_amps.md` (2, 3.7, 4.4, 5, 11, 13), `electric_guitars.md` (6.3, 11.4,
11.5), `distortion_guitar.md`, `jazz_guitar.md` (2.5, 5), `electric_pianos.md` (3.7, 10),
`rotary.md`, `tonewheel_organ.md`, `clavi.md`, `electricgrand.md`, `riff_guitar.md`.

**Web, pages read:**

- [W1] R. Aiken, "What is sag?": https://aikenamps.com/index.php/what-is-sag
- [W2] R. Aiken, "What is negative feedback?": https://aikenamps.com/index.php/what-is-negative-feedback
- [W3] R. Elliott, instrument amplifiers: https://sound-au.com/instamps.htm
- [W4] R. Elliott, source impedance and the loudspeaker: https://www.sound-au.com/z-effects.htm
- [W5] D. Yeh, B. Bank, M. Karjalainen, "Nonlinear modeling of a guitar loudspeaker cabinet", DAFx 2008 (abstract page): https://dafx.de/paper-archive/details/AG5zvKHmRq14rK8R4Uyvew
- [W6] Choosing guitar cables: https://www.soundonsound.com/sound-advice/choosing-guitar-cables
- [W7] Guitar amplifier recording, the test recordings described: https://www.soundonsound.com/sos/aug07/articles/guitaramprecordingaudio.htm
- [W8] DI unit: https://en.wikipedia.org/wiki/DI_unit
- [W9] A dynamic instrument microphone's sheet, in a machine-made transcript: https://wstyler.ucsd.edu/talks/phonmedia/mic_sm57_specs.txt

**Web, seen in search summaries only:**

- [W10] R. Elliott, a piezo preamp: https://sound-au.com/project202.htm
- [W11] The blues harmonica's microphone: https://www.shure.com/en-US/insights/how-the-green-bullet-became-the-definitive-blues-harp-mic
- [W12] Recording a rotary cabinet: https://www.soundonsound.com/sound-advice/q-how-do-you-record-leslie-speaker
- [W13] Damping factor: https://en.wikipedia.org/wiki/Damping_factor
- [W14] Matching a microphone's and a direct line's phase: https://www.soundonsound.com/node/4922985

**Not verified.** No primary measurement of a valve guitar amplifier's output impedance was
found: the figures in 3.7 are two tests by one author. The beaming of a 12 inch cone and [W10]
to [W14] rest on search summaries, not on the pages. The effect programs 97 to 104 and the
synth voice's output were read only in their headers. The [calc] resonances in 3.2 are not the
code's solved responses.
