# Knobs for the bass + lead's triangle: how the wave shapes are mixed (plan, 2026-11-29)

The user: "akai knobs to switch the triangle wave generation (with or without 62 LFOs) to make it possible to interpolate
between square wave and sawtooth (both raising edge and falling edge), sine wave, noise, Ah-sound-wave", the interpolations
"in the most mathematically justifiable way rather than just interpolating the waves directly". Written before the code; section 8
says what was then built and measured. Marks: **[C]** computed for this document (step lengths to harmonics, exactly; C3 where
a pitch matters), **[T]** a known result, **[I]** a choice of ours, to be judged by ear.

## 1. In one paragraph

A wave on this ladder is not a curve but **62 step lengths**: the 32 levels walked up and down, how long on each. Triangle,
sine, square and both saws are five settings of the same 62 numbers, so two knobs move *when* each level is reached and never
average two outputs. The Ah is not a wave at all but a tract, put in as a **power** of a filter. Noise is not a wave either but the **loss
of memory** from one period to the next. So there are three kinds of mixing, each where its own quantity lives: time, log spectrum, coherence.

| quantity | knob | interpolated | why there |
|---|---|---|---|
| rise and fall (falling saw - triangle - rising saw) | K1 | step times | the flanks are where the shape is |
| dwell (triangle - sine - square) | K4 | exponent of the levels' distribution | one family holds all three |
| the 62 LFOs' depth (none .. +-50 %) | K5 | multiplies the step lengths | it already does |
| noise | K6 | coherence, power kept | noise has statistics, not a curve |
| Ah | K7 | log of the tract's response (and its source's step times) | a tract multiplies |

## 2. Why not just `(1-x) A + x B`

1. **Waves cancel.** A falling saw is a rising one with its sign changed. As the counters draw them, half of each leaves
   13 dB less power and 26 dB less fundamental **[C]** (a plain sign flip: silence). Between them should be a triangle.
   K1's middle is exactly the triangle, rms 0.578 against the saws' 0.577 **[C]**.
2. **Phase is not a property of the knob.** Triangle + rising saw as drawn loses 2.8 dB half-way, triangle + square 2.5; sine + square 2.0.
   Lining up the fundamentals takes that down to 0.2-0.6, and the two saws' to 1.2 **[C]**. So alignment mends the level of these pairs, but not the
   points below, and there is nothing to align a vowel or a noise to.
3. **A mix of shapes is not a shape between them.** Half a square and half a saw has two edges, each half as high, at two
   places, where the wave between should have one edge, partly sloped. Two crossfaded saws never pass through a triangle.
4. **The ear works in decibels; the fader does not.** The added bright wave is already within 6 dB of its full level at half
   travel. Share of the audible change (change of an ERB-spaced spectrum, dB) in each quarter of the knob, linear mixing **[C]**:
   triangle to square .64 .22 .09 .05; sine to square .71 .16 .08 .05; triangle to rising saw .49 .29 .14 .08. Most of the sound happens
   in the first quarter and the rest of the knob does little.
5. **Mixing with a sine is only turning the rest down.** The partials keep their slopes and ratios and fall together. A wave between
   a square and a sine has rounder corners: its high partials go first.
6. **Formants fixed in Hz must not be crossfaded.** A wavetable Ah moves its formants with the key. And two crossfaded spectra show
   both sets of peaks, weaker, with the old wave's partials filling the valleys; a tract's peaks should rise and its valleys sink. In the
   log spectrum they do.
7. **Noise has no average wave.** Its expected waveform is zero, so `(1-x) wave + x noise` is a quieter wave with a hiss behind it,
   heard as two sources. What lies between a tone and a noise is a tone with blurred lines.
8. **Independent things add in power.** Linear weights on uncorrelated signals dip 3 dB in the middle **[T]**: so cos and sin there, and only there.
9. **The mixer is hot into a nonlinear ladder.** tanh(a + b) is not tanh(a) + tanh(b): two partial waves intermodulate, a
   single intermediate wave drives the pair as one oscillator does.
10. **The LFOs live on the time axis.** They scale step lengths. Two waves with their own LFOs, added, average the movement away and double
   every edge. On one set of 62 lengths the LFOs need no change, for any shape, and a step of no length cannot jitter: a saw's flyback stays sharp.
11. **The hardware has 32 levels.** A mix of waves makes levels the ladder does not have, and its steps no longer coincide.
   Only the times move here, so the quantised grain, the thing that makes it this machine, stays.
12. **A knob must not bend the pitch.** The fundamental's phase turns 174 degrees from falling to rising saw **[C]** if every wave
   starts at its own zero: turned fast, a pitch blip, and the beating against the 16' saw changes. It is pinned (section 4).
13. **A knob must not be a volume.** The rms goes 0.58 (triangle, saws) to 0.71 (sine) to 1.0 (square) and the fundamentals -3.9 to +2.1 dB **[C]**.
   Loudness has to be held by something that knows the spectrum; a linear mix has a different dip for every pair.

Where linear *is* right, it is kept: step times add linearly (4), independent powers add (6), log responses add (5).

## 3. The wave as 62 lengths

`L[0..61] >= 0`, summing to one period; level `n` on step `n` up (0..31) and `62-n` down. Triangle: all equal. Rising saw:
all the time on the way up. Falling: all on the way down. Square: half on the top level and half on the bottom, the rest none.
Sine: more time near the ends. Every step's ends are band-limited as now (polyBLEP at 4x); lengths of zero merge into one jump.

## 4. Two knobs on the lengths

**Rise and fall, p (K1).** Every up step's share times `p`, every down step's times `1 - p`. So the time at which each level is crossed
moves in proportion to the knob: for a monotone flank that is interpolating the *inverse function* t(v), the one-dimensional optimal
transport map **[T]** (a level moves along the time axis by the shortest way; nothing fades in or out anywhere).

**Dwell, a (K4).** The share of a flank spent on each level is a Beta(a, a) distribution over the ladder: a = 1 uniform, the triangle;
a = 1/2 the arcsine law, which is exactly a sine's **[T]**; a -> 0 all at the two ends, the square. The log density is linear in a, so this
is a geodesic of the exponential family **[T]**; and the sine is passed, not put in. Check on 32 levels **[C]**: sine h3 -55 dB, h5 -56 (pure but
for the grain, highest -42 near h95); triangle h3 -20.9; square h3 -7.4, h2 none. The two knobs combine: a sine with p = 0.8 is a
leaning sine; at a = 0 every p is the same square.

Both are *families*, so a knob position is a point and the same settings give the same wave whatever order they were turned in.

**Fundamental pinned.** The period is turned so that its fundamental keeps the phase the triangle's has (from section 2.12). In-between
turns are latched once a period.

**Loudness held.** The wave's harmonics, K-weighted at the note's own pitch, and with the Ah's gain, give a gain that keeps the loudness
of the triangle at the same key. Computed from the shape without its LFOs, when a knob or the note moves, so the LFOs' own breathing stays.

**Even knobs.** The families are not evenly spaced to the ear (our own dwell knob, raw: .09 .22 .24 .45 by quarter **[C]**; linear mixing is
uneven the other way), so each travel is mapped by its arc length in that ERB spectrum: equal turns, equal changes. The maps (17 points each) are
computed at C3 **[C]**: the spacing depends a little on the pitch, not the shapes.

## 5. Ah

- **A tract is a filter.** The log of its response is what interpolates: `H^x = exp(x log H)`, x the knob, formants at their own Hz
  (an adult's "ah": 730, 1090, 2440, 3400 Hz, about 80-200 wide **[E]**). Built as a cascade of peaking sections, each one's *decibel* gain scaled by x: near enough `H^x` (section 8), minimum phase at
  every x, flat at 0. The formants do not move or double; they rise.
- **Its source** is a wave on the same ladder: a rise over 0.6 of the period, an abrupt fall and a hold of 0.4: the closure's step gives the
  glottal flow derivative's -6 dB an octave **[T]**. The lengths go there linearly in x (the time-axis way again).
- The tract sits on this oscillator only (the shape), not on the 8' pair, so that the lead stays a lead **[I]**.

## 6. Noise

- A noise on this hardware is the counter's levels shuffled, its clock the note: 32 random levels a period (as a C64's noise is clocked by its
  oscillator). Each level is a process of its own across periods, `x' = r x + sqrt(1 - r^2) e`, with `e` from `Rng`: `r = 1` a frozen
  random *wave* (a tone), `r = 0` a noise. Any r has the same power.
- The output is `cos(t) wave + sin(t) x`, with r = cos(t): so the noise comes in with memory, a colour that recolours slowly, and
  forgets as it grows. Power is kept exactly **[T]**; a partial's line widens from a line to a band rather than standing in front of a hiss.
- At the end (t = 90 degrees) it is a noise whose brightness follows the key (a sample-and-hold at 32 x the note: flat to about half that, nulls at its
  multiples). Not white to 20 kHz **[I]**: a C64-like noise was judged the more fitting.

## 7. Knobs (MPK mini, CC 70-77), `lead-bass+lead` and `lead-bass+lead-nolfo`

| knob | it does | it displaces (this instrument only) |
|---|---|---|
| K1 | falling saw (0) - triangle (middle, a small detent) - rising saw (1) | the filter spread |
| K4 | triangle (0) - sine - square (1) | the vibrato depth |
| K5 | the 62 LFOs: none (0) .. +-50 % (1) | the vibrato rate |
| K6 | tone (0) .. noise (1) | the key hardness |
| K7 | none (0) .. Ah (1) | the release |
| K8 | .. Eh (added after the plan) | the volume |
| K3 | .. Oh (added after the plan) | the resonance |

K2 (cutoff) stays. Untouched, nothing changes: not a bit of the sound. `-seq`'s `knob K X` and
`PJ_LEAD_KNOBS=k1,k4,k5,k6,k7` (-1: untouched) set them offline. Smoothed over 30 ms and latched at the period.

Expected cost: one 31-point Beta table a control block while K4 moves; a second 64-tap low-pass only with an Ah; about the rest as now.

Tests: untouched bit-identical; the corner shapes' harmonics against the exact ones; the loudness along each knob within 1 dB; pitch
within 2 c at rest and no blip while turned; fuzz, NaN recovery, real time.

## 8. Built (2026-11-29)

`src/clockosc.h` (`Shape`, `refit`, `planShape`), the knobs in `LeadPlayer::setKnob`. Measured:

- **Untouched:** with no knob turned `lead-bass+lead-nolfo` is byte-identical to before at notes 36, 48, 60, as is the default with the twin below
  off (`PJ_OSC_TWIN=0`); `lead-fusion`(`-hot`) and `lead-saw`, `pad-halo` identical at 48.
- **Shapes** (oscillator alone, 48 kHz): the saws' 2nd harmonic -10 to -12 dB, the square's even harmonics under -150, the sine's 3rd -62. Loudness against the triangle at
  notes 36, 48, 60 (K-weighted): within 0.4 dB for every corner; 0.98 and -0.6 dB at Ah + half noise (not the sum of the parts: a noise through a narrow tract).
- **Through the whole patch** (filter, drive): K1 -0.4 to +0.95 dB, K4 to -0.45, K6 to +1.1 (full noise at note 36), K7 to -1.0. The last two pass the 1 dB aim by 0.1 and 0.03.
- **Turning:** K1 swept over 2 s on a held note moves the fundamental at most 3.5 c (3.2 c when still, the estimate's own floor), no larger sample step than when still.
- **The even maps** were computed, not yet heard. **Not checked:** H^x against the true power of the cascade; pitch dependence of the maps.
- K7 at 1 replaces K1 and K4 (the Ah's own source).

## 9. Two on one counter, left and right

The user: two LFOed bass leads, the waveform in step, 2x62 LFOs at different speeds, one left, one right; and "important to share" the octave-lower
oscillator. Built for both patches (`Osc::twin`): the 16' oscillator is one, its clock, counter, phase and saw the same to both channels. Only the triangle's 62
lengths differ: the right's LFOs have their own random speeds. Each period the right's triangle is turned and scaled so that its **fundamental is the
left's**: the difference of the two fundamentals is -54 to -63 dB (-19 before this, with up to 23 degrees and 0.7 dB between the ears); the second and third harmonics
carry the width (full patch, notes 36 and 48: -23 and -19 dB). Each side has its own ladder and amplifier (the same parts); the bass + lead's
8' is in the middle. The twin runs at depth 0 unless turned (`nolfo`: once any knob is). Through a room only the direct sound is wide (the
room hears the middle). `PJ_OSC_TWIN=0`: one. CPU 1.4 % of a core a voice (0.9).

## 10. Eh and Oh

The user: "add knobs to go to eh and oh". One tract, not three mixed: crossfaded vowels would show both sets of formants (2.6). The amounts give two things:
how far from no tract (1 - the product of (1 - amount): the union, the same whatever the order) and, by their shares, where between the vowels it stands:
formants and widths interpolated in log frequency, heights in dB. So K7 alone is the Ah as before (bit-identical at 0.6) and Ah + Eh
together is a vowel between (about "a" in "cat"). Formants (Hz): Eh 530 1840 2480 3500, Oh 500 850 2500 3400 **[E]**. Loudness at notes 36, 48, 60: to
-1.15 dB (Eh, note 48). Heard (the user, 2026-11-29): "the vowels are great"; K3 and K8 given up for them: yes.

## 11. The LFOs' speeds, the attack, and the rule

The user: "LFOs to have [0.25 to 4.0] extends" (from 0.5 .. 2): built, uniform (`bass_lead.md`). And: "perhaps the LFOs could impact more in the attack
of the note based on velocity, that would raise the overtones more for the attack": each step's length also times exp(a x its LFO), a = 1.5 at the
hardest key, as the velocity squared, gone in 0.12 s (`PJ_OSC_ATTACK`, `PJ_OSC_ATTACKTAU`; **[I]**), in proportion to the LFOs' depth. Triangle alone, 24 voices, C3, from the
first 76 ms: 2nd harmonic at velocity 0.3 / 0.6 / 0.8 / 1.0: -28.8 / -25.6 / -23.2 / -21.0 dB against -30.3 without; all overtones -19.4 / -18.5 / -17.6 / -16.5 against -19.6; the fundamental
unchanged (-1.82); after 0.5 s within 0.3 dB of none.

**The rule** (the user): the total wave length is always normalised to the wanted one and the total DC to zero; local manipulations of the waveform are for overtones, not for
accidental subharmonics or pitch changes; the same wherever similar changes are made in pajupilli. Checked by planning 120000 periods, with the attack and the knobs turning:
length error at most 3.6e-15 of 32 ticks, mean at most 1e-15. With length and DC alone the fundamental's phase still moves *inside* the exact period as the shape does:
12 c at the worst of 24 voices (median 5.7) in a hard attack. So the fundamental's phase and size are held too (2.7 c, the same as with no attack; f/2 and f/3 -97 and -91 dB, without the hold
-86 and -82). The hold stays (the user: yes). `PJ_OSC_HOLD=0`: not held.
