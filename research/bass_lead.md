# Bass + Lead (GM 88): the Minimoog Model D, the SH-101 and the Crumar Bit 01

Studied 2026-11-29, before the redesign of `lead-bass+lead` (section 6).
Tags: **[P]** primary (the makers' manuals, schematic read here), **[R]** a reverse-engineering project's
documented value, not checked by us against the drawings, **[C]** calculated here, **[M]** measured here,
**[I]** inferred.

## 1. What the two instruments are

| | Minimoog Model D | Roland SH-101 |
|---|---|---|
| Oscillators | three, "independent and non-synchronous" **[P1]** | one CEM3340 **[P3]** |
| The sub-octave | any oscillator set an octave lower (RANGE 32', 16', 8' ...): a *triangle* if wanted **[P2]** | a 4013 flip-flop pair on the saw: *square* −1, *square* −2, or a 25 % *pulse* −2 (two diodes). No sine or triangle sub **[P3]** |
| Waves | triangle, triangle-saw, saw, square, wide and narrow rectangle **[P2]** (rectangles 50, 32, 20 % **[R]**) | saw and pulse (width 50 to 0 %, by hand, LFO or envelope), both at once on separate sliders **[P3]** |
| Beating | yes: free oscillators, oscillators 2 and 3 tuned by ear | never: everything from one core |
| Filter | transistor ladder, 24 dB/oct; resonance from EMPHASIS 7.5 up sings **[P1]** | IR3109, four OTA stages, 24 dB/oct; sings **[P3]** |
| Key tracking | off, 1/3, 2/3, 1 **[P2]** | 0 to 100 % **[P3]** |
| Envelopes | two (filter, loudness), attack from 10 ms as specified **[P2]** (1.4 ms from the parts **[R]**); release off, or = the decay (a switch) **[P2]** | one, for both (the VCA may take the gate instead); A 1.5 ms–4 s, D and R 2 ms–10 s **[P3]** |
| Keys | lowest note wins **[P2]**; single trigger **[R]** | gate, gate + trigger, or LFO **[P3]** |

So the usual description of GM 88 ("a sub-octave sine/triangle under a bright saw or square") is the
Model D's way. The SH-101's sub is a square, rounded only by the filter.

## 2. How hard each drives its filter

- **Model D [R, then C].** Saw ±2.09 V, triangle ±1.75 V; VOLUME pots 25 k, 33 k each into 470 ohm. At
  VOLUME 10 a saw puts about ±23 mV on the ladder's pair and a triangle about ±22 mV; saw plus triangle
  ±45 mV, three oscillators ±65 mV or so, against 2 VT = 52 mV: tanh(45/52) = 0.70. That is the thick
  compression. The sources are 1–4 dB down in their own pots. Folkman's modification against
  "intermodulation distortion which occurs when mixing two or more signals" changes R2 from 47 k to 160 k
  and two 27 ohm resistors to 4.7 **[P1]**.
- **SH-101 [P3, then C].** Saw 470 k, pulse 680 k, sub 820 k, noise 150 k into 560 ohm (the order of the
  four read through the ribbon: **[I]**). With a 10 V saw and a 14 V flip-flop about 21, 12 and 11 uA
  peak to peak: ±6 mV for the saw, about ±9 mV for saw plus sub. tanh(9/52) compresses by 1 %: clean.
  The unequal resistors make the fundamentals of the three nearly equal (within about 1 dB).
- **SH-101 resonance [P3].** The filter's output goes through RES and two transistors, is *clipped by two
  diodes back to back*, and returns through 15 k to the input node. The VCA's input is the middle of
  two 150 k resistors, one from the filter's output and one from the first transistor's emitter, which
  follows the RES slider: **[I]** the level out rises with resonance, up to 6 dB, which gives back part
  of the bass that resonance takes. The Model D has no such return.
- **Ours [C].** `kIn` 0.035 on a ramp of ±2.3 V: ±80 mV for *one* source at weight 1, and bass + lead has
  1 + 0.9 + 0.4 + 0.35. We are 3–4 times hotter than a Model D at full volume and 13 times the SH-101.

## 3. The balance, before the filter **[C]**

Relative to the note's own partial (the ring modulator included in ours; resonance, filter and drive not):

| Mix | f/4 | f/2 | 3f/2 | 2f | energy below f |
|---|---|---|---|---|---|
| ours: sub 0.9, sub2 0.4, ring 0.35 | −1.9 | **+5.4** | −4.4 | −6.0 | **63 %** |
| Model D: saw + square 16', equal | – | +6.0 | −3.5 | −6.0 | 61 % |
| Model D: saw + triangle 16', equal | – | +2.1 | −17.0 | −6.0 | 49 % |
| SH-101: pulse + sub −1, full | – | −0.5 | −10.0 | – | 38 % |
| SH-101: saw + sub −1, full | – | +0.4 | −9.1 | −6.0 | 37 % |
| Model D: saw + saw 16', equal | – | −3.5 | −13.1 | −6.0 | 20 % |

- Ours is at the dark end of the table, and only ours has anything at f/4.
- A triangle an octave down has only odd partials of f/2, so it meets none of the saw's: **no beating
  with the saw**, whatever its tuning. So a triangle *divided down from the core* (the ramp plus half the
  ÷2 square is a ramp an octave down; rectified, a triangle) sounds as a free one would, except
  through the filter's curvature. The free oscillators' beating must come from a *second saw*.
- The triangle leaves 3f/2 13 dB weaker than a square sub does: weight without the hollow buzz.

## 4. Where our patch stands **[M]**

- In the GM comparison's probe (with the room): centroid at v96 5.9 ERB now (6.95 when `gm_compare.md` was
  written) against the fonts' 9.2–10.3: much too dark.
- **The attack is not slow.** Dry, `lead-bass+lead` is at −3 dB in 3–11 ms and −1 dB in 6–21 ms, like
  `lead-saw` (window four periods, which sets most of it). The 97 ms in `gm_compare.md` (210 ms now) is
  therefore not the envelope; probably the room building up (**[I]**).
- It hardly decays: −1.9 dB after 1 s for a sustain of 0.8; the overdrive flattens it.

## 5. The Crumar Bit 01 (the user's favourite analog bass: the main reference)

The rack form of the Bit One, 1985; six voices. Read from its own service manual (drawings dated 7-3-85)
**[P4]**, the Bit One owner's manual **[P5]** (the Bit 01's own was not found), and R. Grieb's calibration
notes, measured on real units **[G]**.

- **The oscillator is a staircase [P4].** Per DCO: an 8253 timer dividing a 2 MHz clock, a 4520 four-bit
  counter, and a resistor ladder 24.9 / 49.9 / 100 / 200 k, with the inverted clock through 402 k as a fifth
  bit: a saw of 32 steps (so the timer runs at 16 x the note **[I]**). A transistor with equal collector and emitter
  resistors folds it into the triangle (a trimmer sets the fold); a comparator cuts it into the pulse.
- **What the steps do [C].** A 32-step saw is a true saw with only its harmonics 32, 64 ... missing (the
  drawn resistors, perfect: within 0.1 dB up to the 33rd). The *triangle* keeps its steps: harmonics 31 and 33
  are 30 dB under the fundamental (a smooth triangle's: 60), 63 and 65 at -36. On a low note that is a faint
  grain at 1.7-2 kHz when the filter is open: a sub with an edge, gone as the filter closes. Sharp, unaliased
  steps: no filter between them and the mix.
- **Stacked waves [P4, P5].** Triangle, saw and pulse are *switches*, any together, on both DCOs; each DCO 32',
  16', 8' or 4' and 0-12 semitones up. Mix: saw 47+47 k, triangle 15+15 k, pulse 150+47 k, 56 k feedback.
- **Levels [C, I: the swings taken as 4.8 V, 2.4 V and 12 V].** Fundamentals on the saw's: triangle about +4 dB,
  square +7 dB, 20 % pulse +3 dB. The triangle as a sub is *loud* by the wiring, not by a knob: the DCOs have no level
  controls.
- **Two clocks for the whole instrument [P4, G].** Every DCO 1 runs from F1, every DCO 2 from F2: two
  one-shot-pair oscillators (74LS221), not crystals. Detune moves F2, up to half a tone (a semitone) either way **[P5]**, so
  the beating is the same for all voices and rises with pitch. With detune at 0 a transistor lets F1 pull F2
  ("helps to keep the two oscillators at the same exact frequency" **[G]**): locked, no beating, the phase
  between the two left as the note found it **[I]**. Unison stacks six voices, still only two frequencies.
- **Tuning grid [C].** Whole divisors: under 1 c off up to C4 (1.8 c at worst at C4), 7 c at worst at C6.
- **Filter [P4, G].** CEM3328 (first units SSM2044: soundprogramming.net, not the drawings; 24 dB/oct: general knowledge), 33 nF and 330/470 pF, its resonance singing from 50
  of 63; cutoff 670 Hz at 31, 130 Hz at 15 (about 0.15 octave a step). Fed through 390 k into 1 k **[I]**: two DCOs with everything
  on give some 20 mV: nearly clean, like the SH-101, not driven like the Model D.
- **Amplifier [P4].** LM13700, its linearizing diodes biased (12 k to +12 V): clean too.
- **Control [P4].** Software envelopes, 64 steps, one DAC multiplexed to the voices; the filter's CV smoothed by
  24 k / 24 k / 47 nF (about 0.6 ms). Update rate not found.
- **Velocity [P5]:** to the filter envelope's depth and attack, the amplifier's level and attack, the *pulse
  width* of each DCO, and the LFO rates. "Narrow pulse = 20 % = electric bass, guitar, percussive string".
- Factory basses: 36 Sequencer Bass, 41 Square Piano Bass **[P4]** (their parameters are not in the manuals).

Balance before the filter **[C]**, same measure as section 3:

| Bit 01 mix | f/2 | 3f/2 | 2f | energy below f |
|---|---|---|---|---|
| saw 8' + triangle 16' | +4.2 | −14.9 | −6.0 | 61 % |
| saw + 20 % pulse 8', triangle 16' | +3.2 | −15.9 | −4.7 | 53 % |
| saw + square 8', triangle 16' | +1.7 | −17.4 | −8.5 | 50 % |
| saw 8', saw + triangle 16' | +2.1 | −12.0 | −6.0 | 48 % |
| square 8' + square 16' | 0.0 | −9.5 | – | 41 % |

So 61 % below the note is not in itself a fault: the Bit 01 has as much as we do, but in *one clean
partial* with a nearly clean filter. Ours has f/4, a hollow 3f/2 and an overdriven ladder.

## 6. Built (2026-11-29): the Bit 01's way

`lead-bass+lead` in `src/lead.cc`, on the oscillators of `src/clockosc.h` (`clock_fusion.md`), which gained clocks the
voices share, a pulse width per patch and a place for absent oscillators.
1. **Bass, 16':** the 32-step folded triangle at 1.24 x the saw's swing (its fundamental +4 dB on the saw's) and a saw.
2. **Lead, 8':** a saw and a pulse at 1.2 x its swing, 35 % under the softest key to 15 % under the hardest (20 % at
   velocity 95). **[I]** The pulse is in the sense of section 5's table (partly cancelling the saw's fundamental); which way
   the comparator goes was not read from the drawing. The other way the lead's fundamental is stronger and the f/2 falls from +2..+8
   to -1..-3 dB (measured; the pair beats).
3. **Two clocks,** 4 c apart, for all the voices: no tuning error, wander or jitter (no 2 MHz divisors either). The 16' saw's second
   partial turns slowly against the lead's fundamental (0.3 Hz at C3); without that saw f/2 is a steady +2.7 and 3f/2 -16.5.
4. **Drive:** 0.25 x the fusion's: about 20 mV at the ladder with everything on **[C]**; the amplifier clean, the level made up after it (x4).
5. **Filter:** our ladder, cutoff 10 semitones over the knob's, contour 1.3 (its depth goes by velocity squared), 2 ms / 0.35 s / 0.3,
   resonance x0.6. **Release** x0.4 of the knob's. The CEM3328's resonance law is not modelled.

Measured against the old patch: f/4 gone (-58 dB or less against -3); 3f/2 -5..-11 against -4..-5; centroid at velocity 96 in the GM
probe 7.45 ERB against 5.92 (the fonts 9.2-10.3: still darker); tuning 1-2 c flat over C2-C7 (the clocks' middle
heard at the 16'; it was -6 to -11); level within 1 dB under the old one's in the default room (a 3.3 dB trim moved it 2.4), `levels_data.h` -2.3 to +7.2 (dry it is then 3 dB louder: the clock oscillators lose 2 dB in the room where the old patch gained 1: the room is fed each sound without its level trim, and this patch's trim is 9.5 dB higher; mended by the reverb share, section 8); dry level by velocity parallel to the old within 0.4 dB, the velocity row unchanged; every other
lead tried bit-identical (`lead-fusion`, `-hot`, `lead-saw`, `lead-calliope`, `pad-metallic`, `synth-bass-2` and others).
Heard (the user, 2026-11-29): on a test line "line-new.wav was best so far", over the old patch, no 16' saw, the pulse the other way and a brighter filter (cutoff 16, sustain 0.45): kept. `synth-bass-1/2` on the same oscillators: a possible second step.

A first draft in the Model D's way, written before the SH-101 study, was taken out again, never heard or validly measured.

## 7. Moving waves (2026-11-29; the moving triangle kept, the rest off)

The user: the C64's square with an LFO on its width; a "pulse width" for the triangle, between saw and square by shape-based
interpolation; each of the 32 steps with an LFO of its own on its length, +-20 % or so, the period kept. In
`src/clockosc.h` (`Osc::pwm`, `shape`, `shapeMod`, `warp`; every patch's 0, and without them `lead-fusion`(`-hot`) is bit-identical and
`lead-bass+lead` the same to -164 dB). To try: `PJ_OSC_PWM=0.2`, `PJ_OSC_SHAPE` (-1 saw, 0, 1 square), `PJ_OSC_SHAPEMOD=0.8`,
`PJ_OSC_WARP=0.2`. The LFOs are the voice's own, free (the edge 0.7 Hz, the shape 0.45 **[I]**, the steps' below; the sweeps' within 15 %), and latched
once a period. The shape goes along time (the peak moves; the flanks steepen and the tops flatten), its fundamental held.
Tuning: unchanged with shape; a swept pulse, below.
Two corrections by the user: no steps; then "continuous modulations with sine waves", the square's edge moving +-20 % within the wave, the
average at zero, the up and down levels compensating. So now: the LFOs are sines; `pwm` moves the edge by up to
0.2 of the period (never within 4 % of an end); `warp` moves the same edge by 32 LFOs summed, the same reach (32 independent
lengths of +-20 % would have moved it about 1 % rms, 4 % at most **[C]**). Measured on a square at 110 Hz (60 s):
width 0.30-0.70, levels +-1.15 to +-1.55 (filter ripple included), mean 2e-5 over the minute, at most 0.015 in any 0.1 s.
Tuning read by `-scale`: the moving edge reads up to 11 c flat (pwm 0.2 on `lead-bass+lead`), 8 on a square alone.

The triangle's (the user: "32 LFOs each defining how long the respective 32-level step is, or 62 LFOs if down-steps are separate"):
`triWarp`, `triLfos`: the ladder's 32 levels up and down, 62 steps, each an LFO on its length (at most +-20 % at first, +-50 % below), the period kept and the
average zero. `PJ_OSC_TRIWARP` (0 .. 0.5), `PJ_OSC_TRILFOS=32` or 62 (default). Alone at 110 Hz, 0.1 s windows for a minute, dB of full scale:
fundamental -2 steady; 2nd harmonic (0 in a true triangle) -40 rms up to -30 with 32, -36 up to -27 with 62; 3rd -21 +-2; the grain at
61 and 63, steady -47 and -38 when still (the folded triangle's), moves between -36 and nothing. So a small colour, mostly
at the grain and the 2nd; tuning unchanged.
Then (the user) the steps' LFOs as triangle waves on 32-bit integers: each a wrapping phase, one addition a control block, read as
a signed number (its size is the triangle). `warp`'s 32 the same; the edge's and the shape's single sweeps stay sines.
Each its own speed (the user): 0.45 Hz (`PJ_OSC_LFO` **[I]**) x a uniform random 0.5 .. 2. The figures above are the sines' at 0.15-1.2 Hz.
Then +-50 % for the triangle's step lengths (the user; the square's edge stays at 20 %): `PJ_OSC_TRIWARP` up to 0.5. Measured as above:
32 LFOs: mean 1.0e-06, worst 0.1 s 4.3e-04, peak 1.09; rms dB (min..max)  h1 -2 (-2..-1)  h2 -32 (-78..-23)  h3 -21 (-28..-18)  h5 -30 (-41..-25)  h61 -52 (-87..-42)  h63 -52 (-103..-41);
62 LFOs: mean -1.5e-07, worst 0.1 s 5.8e-04, peak 1.06; rms dB (min..max)  h1 -2 (-2..-1)  h2 -30 (-57..-21)  h3 -21 (-25..-19)  h5 -30 (-42..-26)  h61 -53 (-82..-44)  h63 -54 (-85..-46) (dB of full scale; h = harmonic).

Kept (the user, of the ten renders): with the triangle's 62 LFOs at +-50 % "organic, analog": now `lead-bass+lead` itself (GM 88),
`osc[1].triWarp = 0.5`; line-new, "like I remember crumar bit 01 sound": `lead-bass+lead-nolfo`, the same with the triangle still.
The knobs for the others stay, off. The LFOs' speeds then widened from 0.5 .. 2 to 0.25 .. 4 times the base (the user), still
uniform: the mean speed goes 0.56 to 0.96 Hz; `PJ_OSC_LFOLOG=1` spreads them evenly over the octaves instead (median 0.45 Hz).
The figures above were measured at 0.5 .. 2. Then the Akai knobs and the stereo pair: `wave_morph.md`.

## 8. The room (2026-11-29)

The user: "by default lead-bass could participate more in the reverb, perhaps 60 % reverb and 40 % dry sound". `leadBassSend` in `src/ensemble.cc`
(`PJ_LEADBASS_REVERB`, 0.6; below 0: as before): the reverberant field's energy at the microphones against the direct sound's, the instrument's level
kept by formula. Measured (one line, K-weighted): in the hall the reverberant share was 20.0 % and is 61.5 % (early reflections counted as dry; the send +8.1 dB), loudness +0.2 dB;
in the studio 16 -> 36 %, concert 9 -> 37 %, church 16 -> 45 % (there the early reflections are strong: counted as reverb the dry part is 40 % or less, not measured), loudness -0.9 to -1.3 dB. Dry room and every other
instrument tried (`lead-saw`) byte-identical; both bass + lead patches take it. The room also reaches the other players' resonances more **[I: not measured]**.

## Sources

- **[P1]** R. J. Folkman, *The minimoog Model D Technical Service Manual*, Moog Music (7/73). The scan has no
  schematics. https://www.synfo.nl/servicemanuals/Moog/MINIMOOG-D_SERVICE_MANUAL.pdf
- **[P2]** Moog Music, *The minimoog synthesizer operation manual* (the copy with the 6/12/71 sheet).
  https://funkwerkes.com/web/wp-content/techdocs/MixedProAudio/Minimoog-Manual.pdf
- **[P3]** Roland, *SH-101 Service Notes*, first edition, 1 Nov 1982: specifications, block diagram, circuit diagram.
  https://archive.org/details/roland_SH-101_SERVICE_NOTES
- **[R]** *Mini Moop* (GitHub user tfraudet), README: values it attributes to the service manual's drawings and ngspice.
  https://github.com/tfraudet/mini-moop (AGPL: facts cited, no code used)
- **[P4]** Crumar/Bit, *Bit 01 Rack Expander, schematic diagrams* (7-3-85), parts and preload program list.
  http://www.synth-db.com/synths/Crumar/Bit%2001/Bit%2001.php
- **[P5]** G. Dall'Oglio, *Bit One owner's manual* (same page).
- **[G]** R. Grieb (Tauntek), *Some info about calibrating the Crumar Bit01* (2020). http://www.tauntek.com/CrumarBit.htm
- T. Wiltshire, *A study of Sub-Oscillators*: the SH-101 divider, and an octave-down ramp from ramp + square.
  https://electricdruid.net/a-study-of-sub-oscillators/
