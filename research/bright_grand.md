# The semi-concert grand as General MIDI 2 (Bright Acoustic Piano)

Status: 2026-11-20. Research first (sections 1-6), then the build plan (section 7) and what was
built (section 8). Adds to `research/piano.md` (the concert grand, the model's base),
`research/piano_variants.md` §2 (the bright piano as a voicing and miking of the grand) and
`research/piano_design.md` (the `PianoDesign` struct). Where those already say a thing it is not
repeated.

Tags: **[web, source]** looked up for this note (section 9); **[paper]** from the acoustics
literature as cited in piano.md; **[calc]** worked out here; **[memory]** from general knowledge,
not looked up, to be checked before it is relied on. Numbers in the plan are starting choices
for the model, not claims about the instrument.

## 1. Short answers

- **What it is.** Its maker's 7'6" semi-concert grand of the hand-built line: 229 cm long,
  157 cm wide, 102 cm high, 400 kg **[web, Kawai SK-7 page]**. Built at its maker's Ryuyo grand
  factory and finished (regulated, voiced) by its Master Piano Artisans **[web, Kawai]**. The
  size of a 227 cm grand (227 cm) and a 227 cm grand (227 cm), between a 211 cm grand (211 cm) and a D
  (274 cm) **[web, Steinway; memory for the C7]**.
- **Why it fits "bright acoustic piano".** Its maker's own words are "brilliant treble, resounding
  bass" and "second only to the large concert grand in full-bodied tone and exceptional dynamic range"
  **[web, Kawai]**. A dealer who owns the 7' smaller semi-concert grand says it "can sound as bright as a one maker or
  another maker" when wanted, its clarity "more even across the scale" than a 211 cm grand's, and
  "dynamically even throughout the range" where the B's "projection and sustain dip in the 4th
  and 5th octaves" **[web, Merriam Music]**. That is the timbre GM 2 names: a grand that is
  clear and singing in the treble, brighter than a concert grand, not the glassy edge of a
  worn or lacquered hammer.
- **Where the brightness comes from, physically.** (1) The hammers: its maker presses its felt to a
  high compression and needles it down at the factory **[web, Kawai voicing bulletin 71-211]**:
  a firm core under a worked shoulder. Shiko Seion hammers use no heat and no chemical
  hardeners **[web, Kawai; Alamo Music]**: the firmness is in the felt itself, so it grows with
  the blow (a "pressed" bright, not a lacquered bright). (2) A shorter scale: a 2.29 m case has
  bass strings about 1.66 m long instead of 2.0 m **[calc, section 3]**; the wound strings are
  ~1.5x stiffer and the low tenor ~2-3x, so their upper partials stand sharper and stronger
  against the fundamental. (3) A smaller, stiffer board: higher lowest resonances, a little less
  low fundamental from the bass; the treble's share rises. (4) How it is recorded: close.
- **What it is not.** No measured decays, inharmonicity or spectra of an semi-concert grand were found (nor of
  any its maker grand: the literature measures concert grands and other grands). Its tone is described only by
  the maker, dealers and players; the model's numbers are therefore derived from the concert
  grand's fitted ones by the physics of the differences.

## 2. The instrument as built (what is known)

| Part | semi-concert grand | Tag |
|---|---|---|
| Size | 229 x 157 x 102 cm, 400 kg | [web, Kawai SK-7 page] |
| Action | Millennium III ABS-Carbon: carbon-fibre-reinforced ABS parts in place of wooden ones (wippens, jacks, flanges); extended keysticks, lengthened to match those of the 9' large concert grand; concert-length key buttons; dual-pivot damper action for graded half-pedal | [web, Kawai technology page] |
| Hammers | Shiko Seion ("ultimate voicing"): New Zealand and Australian long-fibre wool, hand-pressed, no heat, no artificial hardeners; double-felted on mahogany moldings; voiced by hand by Master Piano Artisans | [web, Kawai; Alamo Music; Merriam Music] |
| Hammer pressing | "pressed for high compression of the felt", "premium high density felt", deep needling of the shoulders in two stages at the factory (the first by machine before hanging) | [web, Kawai voicing bulletin 71-211] |
| Soundboard | solid spruce, tapered (thicker in the middle, thinner at the rim), "Kigarashi" naturally aged (no kiln, no chemicals); SK-5/6/7 only. Ezo spruce on the semi-concert grand and large concert grand from a small remaining stock (one dealer); Sitka on the large concert grand (another dealer): sources disagree | [web, Kawai; Alamo Music; Merriam Music] |
| Ribs and crown | not published. Its maker crowns by rib shape on its K uprights (full-length ribs notched into the liner) | [web, Kawai K series]; [memory] that grands crown mostly by curved ribs |
| Rim | "Konsei Katagi": a blend of small-pore hardwoods (brightness, projection) and dense large-pore ones (warmth); the SK-5 page names rock maple and mahogany. The semi-concert grand's species are not listed | [web, Kawai; Alamo Music] |
| Beams | four, aged spruce (Sitka) | [web, Kawai SK-7 page; Kawai technology] |
| Bridges | boxwood caps | [web, Kawai technology] |
| Agraffes | concert agraffes machined from solid billet brass, keys 1-54; a capo bar from key 55 (G4) up | [web, Kawai SK-7 page] |
| Duplex | front and aliquot (back) duplex scaling | [web, Kawai SK-7/SK-6 pages] |
| Bass strings | "Temaki": copper-wound by hand | [web, Kawai] |
| Treble wire | not published. Neither one wire maker nor one wire maker is named anywhere; Japanese makers commonly use Japanese wire (another maker) | [web: nothing found]; [memory] |
| Pedals | three: damper, sostenuto, soft | [web, Kawai] |

## 3. Scale and strings (derived)

Nothing of the semi-concert grand's scale is published. Derived **[calc]** from the case lengths of grands whose
longest string is known: 155 cm grand (155 cm) 116 cm **[web, forum]**; the model's concert grand (274 cm)
2.01 m. A line through them (L = 0.706 x case + 0.07 m) gives **1.68 m** for 229 cm, and
1.36 m for a 183 cm A1 (forum owners report 1.27-1.42 m). Taken: **A0 1.66 m**.

| | Model grand (D-like) | semi-concert grand (model) | Why |
|---|---|---|---|
| Wound strings | keys 1-20 (A0-E2) | keys 1-20 | a 7'6" grand's break is near the D's **[memory]** |
| A0 length | 2.01 m | 1.66 m | above |
| E2 (key 20) | 1.33 m | 1.16 m | the bass bridge shorter by the case |
| F2 (key 21), the lowest plain | 1.90 m | 1.44 m (x 0.76) | the long bridge's low end moves in most where the case is shorter |
| C3 / C4 / C5 | 1.31 / 0.695 / 0.368 m | 1.06 / 0.625 / 0.368 m | from C5 up all grands' scales nearly agree **[memory]** (piano_variants.md §3.1) |
| B, wound (same core and tension) | 8e-5 (A0), 4.5e-5 (key 13) | x (L_D / L)^2: 1.17e-4, 6.0e-5 | B ∝ d^2 / (L^4 f^2) and T ∝ L^2 [calc] |
| B, plain (the grand's gauge, 0.96 of it at F2 thinning less up to C5) | 5.8e-5 (F2), 3.0e-4 (C4) | 1.4e-4 (F2), 3.5e-4 (C4) | B ∝ d^2 / L^4 [calc] |
| Strike | 0.122 to C5, to 0.07 at C8 | the same | the strike line is a hammer-line on every grand; no semi-concert grand figure found |

- The duplex (front and aliquot) lengths are not modelled (as on the grand, piano.md §10).
- The agraffes to key 54 and the capo above it: the capo bar's V-shape gives a slightly harder
  termination than an agraffe **[memory]**; not modelled.
- Tuning: the shorter scale's higher B stretches the tuning by itself through `tuneByPartials`
  (2:1 octaves up, 6:3 down): **[calc, in the build]** the bass about 2-4 c lower and the top
  about 3-6 c higher than the 274 cm concert grand.

## 4. Soundboard

- its maker's board is tapered solid spruce **[web]**, as the model's (9 mm in the middle to 6 mm at
  the rim). Whether Ezo or Sitka on a given semi-concert grand is not settled **[web, sources disagree]**:
  Ezo is described as very reactive and long-sustaining ("next to one maker's red spruce, some of
  the longest sustain times") **[web, Merriam]**. The model keeps the grand's spruce constants.
- Size: the case 45 cm shorter, as wide. The model board: the grand's outline kept for the first
  1.5 m from the belly rail (the treble end of all grands is alike), the tail drawn in to end at
  1.70 m instead of 2.12: **1.77 m^2, 11.4 kg** (the grand's 1.98 m^2, 12.8 kg) **[calc,
  tools/brightboard.py]**. (First tried: the whole outline x 0.80, 1.58 m^2: the treble bridge then
  ran near the bent side and single keys of the top two octaves fell 10-15 dB into dead spots,
  4.5-5 dB rms off their neighbours against the grand's 2.3.)
- Resonances: lowest 78, 128, 174 Hz (the grand's 80, 126, 170); 256 resonances reach 2.42 kHz
  (the grand's 2.29). Bridge impedance on the long bridge (300 Hz-2.5 kHz): 2200-3800 kg/s; at A0
  below 300 Hz ~700 kg/s (the grand's 770-1060) **[calc]**.
- Rim: a hard blend with maple **[web]**: the model has no rim; a reflecting rim keeps energy in
  the board (longer sustain): the board's loss slightly lower (section 7).

## 5. Hammers and action

- **Hardness relative to a 274 cm concert grand.** No published hardness numbers for any maker. What is
  documented: its maker presses for high compression and needles down **[web, Kawai bulletin]**;
  One New York maker hangs soft hammers and brings them up with lacquer or hardener; Hamburg
  hammers are firmer, needled down **[memory, technicians' common knowledge]**. Its maker without
  hardeners means: hard at depth, worked soft at the surface (the shoulders needled): soft blows
  stay round, loud ones bloom brighter. In the model that is a stiffer felt `K` from the middle
  up with the same nap (the needled surface) and the same hardening exponent (`colour`).
- **Mass.** The Millennium III action replaces wooden parts with ABS-carbon but the hammers are
  felt on mahogany as on any grand: 11 g bass to ~4-5 g treble **[paper, KTH/Conklin; memory]**.
  The semi-concert grand's keys are long (large concert grand length) for even leverage **[web, Kawai]**: no change to the
  hammer's mass; its speed per velocity as the grand's player gives.
- **Voicing target.** The bulletin's advice for a too-bright treble is fewer, shallower needles
  in the high treble **[web]**: its maker's own treble is voiced to be brilliant and is softened by
  the technician to taste: the model's treble hammers stiffer by a larger factor than the bass.

## 6. The tone as described

| Quality | Said of the semi-concert grand / hand-built line | Against | Source |
|---|---|---|---|
| Brilliance | "brilliant treble"; "can sound as bright as a one maker or another maker", but also "some of the darkest tones" (the smaller semi-concert grand: wide palette) | 227 cm grand: bright by reputation and "heavily recorded on pop records"; large concert grand "on the brighter end" | [web, Kawai; Merriam; piano_variants.md] |
| Clarity | "clean, clear tone" (credited to the billet agraffes); clarity even across the scale | 211 cm grand less even | [web, Kawai; Merriam] |
| Evenness | "dynamically even throughout the range"; the treble "consistent with the rest" | B dips in octaves 4-5; another maker's treble less consistent | [web, Merriam] |
| Sustain | "a sustain matched by only one or two other makes in the world" (Ezo board) | | [web, Merriam] (a dealer's claim) |
| Bass | "resounding bass" | | [web, Kawai] |
| Warmth | "very warm but also very colorful" (large concert grand); "not as clear and defined as a another maker or another maker" (large concert grand) | Hamburg D more blended; large concert grand brighter | [web, Merriam, CFX/D/SK-EX] |
| General | its maker "warm, even tone"; concert-grand maker "richer, more complex, more variable" | | [web, Mark Goodwin Pianos] |

Reading for the model: brighter and clearer than the concert grand from the tenor up, even from
key to key, a sustaining treble; a full but not boomy bass; not harsh (the upper partials grow
with the blow, the soft notes stay round).

**Measured numbers.** None found for the semi-concert grand (searches for its maker inharmonicity, spectra, decay
and strike-line data gave only 274 cm concert grand and one maker measurements) **[web: nothing]**. The model
keeps the concert grand's fitted losses (piano.md §11) and changes only what the physical
differences change.

## 7. Build plan: PianoDesign, semi-concert grand against the concert grand

| Field | Grand | semi-concert grand | Reason |
|---|---|---|---|
| `key[].len` | 2.01 m (A0) .. 1.33 (E2); 1.90 (F2) .. 0.368 (C5) | 1.66 .. 1.16; 1.44 .. 0.368 | §3: a 229 cm case |
| `key[].B` | stiffness(key) | wound x (L_D/L)^2; plain from the wire (gauge x 0.96 at F2 to x 1 at C5) | §3 |
| `key[].tension, mu` | | wound: the grand's tension, mu for the pitch; plain: from the wire | |
| `key[].K` | fitted | x 1.0 (A0) rising to x `PJ_BRIGHTGRAND_HARD` (2.0) at key 40 and x `PJ_BRIGHTGRAND_HARDTOP` (2.5) from key 64 | §5: high-compression felt; the treble brilliant |
| `key[].nap` | 0.9 mm (C4) | x `PJ_BRIGHTGRAND_NAP` (0.5; first planned 0.8) | a dense pressing, only the shoulders needled: a thinner loose layer. Measured to be the main lever (section 8) |
| `key[].colour, pivot, p, mh` | | the same | no hardener: the felt's law as the grand's |
| `key[].loss, b2, b3` | | the same | the wire is wire |
| `strike` | | the same | no data |
| `unisonCents` | 0.08 .. 0.03 c | the same | this grand is tuned by its artisans as finely as a concert grand |
| `tuneByPartials` | 2:1 up, 6:3 down | the same rule, on the new B: more stretch | §3 |
| `board` | pianoboard_data.h, 1.98 m^2 | brightboard_data.h, 1.58 m^2 | §4 (tools/brightboard.py) |
| `boardLoss` | 1.0 | `PJ_BRIGHTGRAND_ETA` 0.7 (planned 0.85) | the long-sustaining board and the hard rim (§4, §6): a dealer's claim, a small step |
| `mic[]` | crossed figure-of-eights 0.65 m over the strings, 0.5 m from the belly rail | 0.30 m over the strings (`PJ_BRIGHTGRAND_MICZ`; planned 0.35), 0.40 m from the belly rail (`PJ_BRIGHTGRAND_MICX`), the same angle and pattern | a studio/pop grand miked close over the hammers' half of the board |
| reverb send (src/ensemble.cc) | +1 dB (`PJ_PIANO_REVERB`) | the others' (0 dB) | close mics: a drier picture |
| `seed` | 4242 | 7007 | its own unisons and tilts |

No EQ: the brightness is the hammers', the scale's and the board's, and the close microphones'.

## 8. As built (2026-11-20)

Files: `src/brightgrand.h/.cc` (`brightGrandDesign()`), `tools/brightboard.py` -> `src/brightboard_data.h`,
`src/pianoinst.cc` (`-inst bright-piano` is a `PianoModel`), `src/bassinst.cc` (the table),
`src/midifile.cc` (GM 2 -> bright-piano, else grand-piano), `src/levels_data.h` (+4.6 dB),
`src/velgain_data.h`, `tools/test.py` (`bright_piano()`). The concert grand renders
bit-identically to before (a `-seq` of chords and a 20 s `-play`, compared byte for byte).

**What moved the brightness, and what did not** (above-2 kHz share of C3/C4/C5, first 0.5 s, at
velocities 64 and 96): the felt's stiffness K x10 gave +2..+5 dB; the hardening exponent +2
+1..+3; the hammer mass x0.5 +1..+3; the hammer's width, the pivot force under 1 dB. The nap
(the loose outer layer) was the lever: x0.5 thick gave +7..+12 dB at velocity 64, +1..+6 at 96,
and leaves the softest blows round. A stiffer nap (napK x3) made it darker, not brighter.
The close microphones gave little by themselves (the model hears only the board, not the
strings' own sound).

**Measured (velocity 80 unless said):**

| | grand-piano | bright-piano |
|---|---|---|
| Tuning (`-note`, cents; C1 by its partials) | -7 (C1) .. +3 (C7) | -15 (C1), +10, +1, -5, +2, +3, +10 (C2..C7) |
| B at C1 / C2 / C3 / C4 | 6.9e-5 / 5.0e-5 / 1.1e-4 / 3.0e-4 | 1.0e-4 / 9.2e-5 / 2.3e-4 / 4.3e-4 |
| Level range, middle C, velocity 16 -> 127 (the model's own) | 31.5 dB (A-weighted LAFmax) | 29.4 dB (LAFmax); 25.8 dB (rms, first 0.3 s) |
| Above 2 kHz, C3 / C4 / C5, velocity 64 | -45 / -62 / -37 dB | -30 / -37 / -25 dB |
| 4-8 kHz at velocity 120-127, C3 / C4 / C5 | -42 / -52 / -46 dB | -37 / -36 / -34 dB |
| Above 2 kHz at the softest (grand: velocity 20; bright: 16), C3 / C4 / C5 | -59 / -66 / -51 dB | -67 / -60 / -53 dB (round) |
| Fall to -20 / -40 / -60 dB: C1 | 4.1 / 14.6 / 20+ s | 3.4 / 11.9 / 20 s |
| C2 | 2.5 / 10.6 / 20+ | 1.6 / 6.2 / 16.9 |
| C3 | 2.0 / 8.6 / 19.3 | 2.3 / 8.0 / 19.8 |
| C4 | 1.2 / 5.7 / 17.8 | 2.4 / 9.5 / 15.9 |
| C5 | 1.2 / 4.7 / 11.8 | 1.2 / 3.6 / 8.5 |
| C6 | 1.0 / 1.7 / 6.4 | 0.9 / 1.9 / 5.5 |
| Evenness, rms off the neighbours (A0-E4 / F4-C#6 / D6-C8), velocity 100 | 0.9 / 0.9 / 2.3 dB | 0.8 / 1.0 / 2.5 dB |
| Level trim (`tools/levels.py` measure(), median -28.2 LUFS) | +9.8 | +4.6 (raw -32.8 LUFS) |
| Cost, one note / pedal down (a machine at load 60) | 3.1 / 11.7 us a sample | 3.4 / 12.1 us a sample |

**Against FluidR3 GM's Bright Acoustic Piano** (TiMidity++, the same MIDI notes, keys C2-C7):
FluidR3's GM 2 is its GM 1 sample 3 dB louder, with the same spectrum: about -15 dB above
2 kHz at C2-C4, -10 at C5, -5 at C6, at every velocity (one layer, a filter). Here the share
grows with the blow: C4 -63 / -53 / -35 / -28 / -24 dB at velocities 16 / 40 / 64 / 96 / 127; at
a hard blow the bright piano reaches FluidR3's middle-register brightness, and stays 6-14 dB under
it at 4-8 kHz (FluidR3 -21 .. -30 dB: its samples' hammer noise and close miking). The velocity
curves (with `src/velgain_data.h`'s row) agree within 1.5 dB from 16 to 127. FluidR3's treble
dies sooner (C5 -20 dB in 0.57 s, here 1.2 s).

**Still open:** nothing of the semi-concert grand is measured, so its scale, felt and board are derived (sections
3-5) and the brightness is set against the grand and FluidR3, not against a recording of an
semi-concert grand. The duplex scale, the capo's termination, the strings' own radiation near the close
microphones and the hammers' knock are not modelled. C5 and C6 sustain a little less than the
grand's (the shorter board's bridge), against the makers' claims of a long-singing treble.

## 9. Sources

- Kawai America, SK-7 page: https://kawaius.com/shigeru/models/sk-7 (specification, agraffes 1-54,
  front and aliquot duplex, tapered solid spruce, four beams, tone claims).
- Kawai America, Shigeru technology: https://kawaius.com/shigeru/technology (Millennium III,
  extended keys, Shiko Seion, Kigarashi board, Konsei Katagi rim, boxwood bridge caps, billet
  agraffes, Temaki bass strings, SOLID design).
- Kawai America, Shigeru models: https://kawaius.com/shigeru/models; SK-5 and SK-6 pages at
  shigerukawai.com (tapered board; rock maple and mahogany rim on the SK-5).
- Kawai Service Bulletin 71-211, Voicing:
  https://kawaius.com/wp-content/uploads/2025/08/Voicing-Manual-Kawai.pdf (as quoted in search
  excerpts; the PDF itself returned 404 when fetched).
- Alamo Music, Shiko Seion hammers: https://alamomusic.com/pages/shiko-seion-hammers; Konsei Katagi
  rim: https://www.alamomusic.com/pages/konsei-katagi-rim.
- Merriam Music, "Our Shigeru Kawai SK-6": https://merriammusic.com/studio/the-piano (SK-6 against
  Steinway B, Yamaha C7, Fazioli, Mason & Hamlin; Ezo spruce).
- Merriam Music, "Yamaha CFX vs Hamburg Steinway D vs Kawai SK-EX":
  https://www.merriammusic.com/blog/yamaha-vs-kawai-vs-steinway/ (impressions of sample libraries).
- Merriam Music, "10 interesting facts about Shigeru Kawai": https://www.merriammusic.com/pianos/shigeru-kawai/
  (Ezo on SK-7 and SK-EX).
- Mark Goodwin Pianos, "Steinway vs Shigeru Kawai":
  https://markgoodwinpianos.co.uk/steinway/comparisons/steinway-vs-shigeru-kawai.
- PTG forum, Steinway S longest string 45 1/2": https://my.ptg.org/discussion/steinway-b-stringing
  (and an A1 owner's 1.27-1.42 m, PianoWorld).
- Jaatinen & Pätynen, JASA 2022 (inharmonicity of every string of a Steinway D): the literature's
  measurements are of Steinways; none of a Kawai was found.

## 10. The grand's later voicing taken over (2026-11-24)

After section 8 the concert grand gained much that the bright piano, built from `grandDesign()`
alone, did not have. `designFor()` (src/pianoinst.cc) now gives both grands the same: the blow's
vowels, the bass's bloom, the upper partials' shorter sustain, the pitch's glide at a loud blow,
the top strings' voicing (`topBridge`, `topUp`, `topF0`), the strike at an eighth of the string,
restrikes, the long strings' larger swing, the strings behind the bridge (at the concert grand's
shares of the speaking length: the bright piano's own rear lengths are not published), the
bridge's slower hand-over (`bridgeIn`, `bridgeBass`), the tuning (the concert stretch table and
`-tuning grand-piano:...`, in place of `tuneByPartials`), and the board's regions placed in the
room. Kept its own (sections 3-5, 7): the string lengths, wire and stiffness, the felt (K, nap),
the board, its loss, the close microphones. `PJ_BRIGHTGRAND_GRANDVOICE=0`: the earlier model.

Measured against the earlier model (one note, close mics): the bass 6-8 dB louder and its
sustain the grand's (the level at 2-3 s against the start: A0 -17 -> -8 dB, C3 -19 -> -9 dB);
above 2 kHz still 10-25 dB over the grand in the middle at velocity 48-100 (C3 at 100: equal).

Calibrated again, as played from a MIDI file in the room, A-weighted, against the grand:
- the keys evened in the model (`PianoKey::levelDb`, `PJ_BRIGHTGRAND_EVEN`): by itself the
  tenor (A1-D#3) stood ~3 dB under the grand's balance and the treble (C5-A6) 3-5 dB over;
  src/gmkeys_data.h's row (fitted to the earlier model) removed;
- src/velgain_data.h's row: the stroke that gives the grand's loudness at each velocity;
- src/levels_data.h: 9.8 (with gmlevels' -4.5): the grand's level at C3-C5. The earlier trim
  dated from before the grand's changes and left the bright piano ~8 dB under the grand in a mix.
After: the smoothed key balance within 2 dB of the grand's, the velocity response within ~2 dB
from velocity 24 up (median of C2-C6).

## 11. Soft notes soft, the brightness a shade (2026-11-25)

The owner: the bright piano sounded toyish beside the grand; soft notes should be soft on it too,
and the difference in brightness a subtlety, not a caricature. Measured (single notes, dry, and as
played in the room):

- One colour at any touch: 2-4 kHz from velocity 50 to 110 rose 31 dB on the grand's C3 and 6 dB
  on the bright piano's (G3 27 / 3, C4 29 / 9). The felt 2-2.5 x the grand's with half its nap
  was through at a gentle blow. Now `PJ_BRIGHTGRAND_HARD` 1.3, `HARDTOP` 1.5, `NAP` 0.85 (were
  2.0, 2.5, 0.5): the share above max(1.5 kHz, 3.5 f0) over the grand's, mean of G2-D6, at
  velocity 35 / 60 / 85 / 115: +8.6 / +10.0 / +4.5 / +4.2 dB -> +1.2 / +4.4 / +3.3 / +3.3; the
  rise from 35 to 115 as the grand's. The nap from 0.85 to 1.0 changes under 1 dB more: what is
  left is the scale, the board and the close microphones.
- The top two octaves died in half the grand's time (G6 dry: -20 dB in 0.15 s, the grand 0.5):
  the concert grand's `topBridge` 4.8 on a board that already moves more at those bridge points.
  `PJ_BRIGHTGRAND_TOPBRIDGE` 1.5: C6 1.1 s, D6 1.1, E6 0.7, F#6 0.4, G#6 0.5 (the grand 1.3, 0.8,
  0.5, 0.7, 0.5); the levels unchanged.
- Calibrated again against the grand: `kEvenDb` (the 9-key mean within ~0.5 dB of the grand's
  balance), src/velgain_data.h's row (within ~1 dB from velocity 40, 0.3 dB from 56; the softest
  two velocities 2-3 dB over), src/levels_data.h 10.7.

Kept its own: the shorter scale and its stiffness (1.5-2.6 x the grand's from G2 to C4), the
board, the close microphones. Not changed: single low partials missing at some keys (C2's third,
C5's third); E5-A#5 still fall to -20 dB in ~1.2 s against the grand's 1.6-2.2 s. Octaves were
checked and are in tune (2:1 within ~4 cents on both).

## 12. The grand moved on: its 2026-12-02 voicing (2026-12-04, a candidate)

The grand took, by the owner's ear on 2026-12-02, the hereditary felt (`relaxMix` 1) and lighter treble
hammers with a steeper felt (`PJ_PIANO_TREBLEMH` 0.5, `_TREBLECOL` 3); the bright piano was kept out of
both (`!bright`). By section 11's measure (the share above max(1.5 kHz, 3.5 f0) in the first half second,
G2-D6, over the grand's) it no longer stood a shade over the grand:

| velocity | 35 | 60 | 85 | 115 |
|---|---|---|---|---|
| section 11, the owner's (2026-11-25) | +1.2 | +4.4 | +3.3 | +3.3 |
| 2026-12-04, as it is | -1.9 | -2.7 | -2.7 | -2.1 |
| the grand's treble hammers alone | -6.1 | +0.4 | +1.0 | +1.3 |
| the grand's felt alone | +2.8 | +2.0 | +0.3 | -0.4 |
| both (`PJ_BRIGHT_GRANDWORK=1`) | -0.0 | +4.3 | +2.9 | +2.8 |

As it is, at 60 its tenor (G2-E3) stood 2.3 dB under the grand, its treble (C5-D6) 8.7; with both
+3.8, +5.9 (F3-B4) and +2.3. The felt alone overshoots the middle (C4 +13). Each key played by the stroke
that keeps its level (`src/brighttrim_data.h`, `tools/pianotrim.py --bright`). `tools/test.py`'s check now
asks for section 11's shade (+1..+6 dB at 60/85/115, no register under the grand at 60), not the +6 dB
median above 2 kHz from before the owner's word. Off until heard.
