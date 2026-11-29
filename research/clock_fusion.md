# The clock fusion (`lead-fusion`): staircase oscillators on their own analog clocks, fused as a three-oscillator monosynth

Built 2026-11-29 (`src/clockosc.h`, hooks in `src/lead.*`). The owner: "a fusion of Crumar-type oscillators, but keep them
analog and all with different clocks, then fuse them the same way as in a Minimoog D". The sources are in
`bass_lead.md` (sections 2 and 5: the Bit 01's schematic, the Model D's levels); nothing new was looked up.

- **From the Bit 01:** a 32-step resistor-ladder saw (24.9 / 49.9 / 100 / 200 k, fifth bit 402 k), folded to a
  triangle, cut to a pulse; the waves switched together; the triangle at 16' loud; a harder key a narrower pulse
  (50 to 20 %).
- **Changed, as asked:** its two clocks for the whole instrument and its whole divisors are gone. Each oscillator of
  each voice has an analog clock at 32 x the note: tuned within a cent, 1.5 c rms of wander over 20 s, 0.4 c of
  flicker, a jitter at each wrap [all E]; its ladder's resistors within 1 %, its fold off by up to 2 %. `PJ_FUSION_GRID=1`
  brings divisors of a 2 MHz clock back (a separate clock for each oscillator).
- **From the Model D:** three free oscillators (8' saw + pulse, 8' saw 5.5 c over the first, 16' triangle) into the mixer, about 22 mV
  each at the ladder's pair (2 VT = 52 mV), the transistor ladder, a filter and a loudness contour, a 35 ms glide
  on a slur (`PJ_FUSION_DRIVE`, `PJ_FUSION_DETUNE`). Not built: the output patched back into the external input, its
  noise, its keyboard's low-note priority, its 1/3 and 2/3 tracking (ours is 1/2).
- **Measured.** PJ_ANALOG=0, no detune: within 0.21 c C4-C7; off the harmonics -100 dB at C4, -68 at the worst
  (C6) against `lead-saw`'s -49 and -40. (4x, a polyBLEP a step, a 64-tap low-pass.) Beating at 5 f0 on C4:
  17 dB deep, its rate different from one note to the next (4.0 and 1.9 Hz). 0.8 % of a core (saw 0.5). The
  other leads are bit-identical. Level by `levels.py`, GM level and velocity row as `lead-saw`'s.

Heard (the owner, 2026-11-29): `fusion-mfn-new` (the fusion at drive 1 as Money for Nothing's lead) and `fusion-new3-hot` (drive 2)
"sound good": both kept, the second as `lead-fusion-hot`.

No GM program plays it: `-inst lead-fusion`, `-reinstrument lead-saw=lead-fusion` or `lead-bass+lead=lead-fusion`.

## 2. The hand on the knobs (`src/knobride.*`)

The owner: "on a lead-bass synth there would be a lot of knobs, those knobs can be turned gently to vary the sound and to build
up tension". With `-play`, on `lead-fusion`, `lead-bass+lead`, `synth-bass-1` and `-2` (not a channel riding CC 71 or 74
itself): into a section that grows up to eight bars of opening (+10 semitones of cutoff, then emphasis +0.12, and on
the fusion the detune x1.5 and the mixer x1.35), let go within a beat at the arrival (+3.5, easing over eight bars); into one
that thins two bars closing (-5); between, leaning up to 3 semitones with the part's own rise or density, every four bars; the
end closes. All [E]; a section is the whole band's onsets, two bars against two. `PJ_KNOBRIDE` scales it.

The owner (2026-11-29): "shouldn't get louder I think, otherwise ok and interesting". Each setting of the ride is now probed on a nominal voice at
the part's low, middle and high keys (0.6 s, K-weighted; `LeadPlayer::setRide`) and its level made up, at most 12 dB. On the fusion
as Money for Nothing's lead the ride moved the part by up to 2.3 dB (0.9 rms) a 4 s window, now 0.7 (0.4); the synth bass and the bass + lead by
0.4 before and after. In the heard file (40-100 s) the mix with and without the ride differs by 0.1 dB at most.
