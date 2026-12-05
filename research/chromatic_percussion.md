# The chromatic percussion (General MIDI 9–16): what was built, and on what numbers

Status: 2026-11-16. Built: `-inst celesta`, `glockenspiel`, `music-box`, `marimba`, `xylophone`,
`tubular-bells` on one engine (`src/bars.h/.cc`, `src/barsinst.*`), and `dulcimer` on the piano's
strings (`src/dulcimer.cc`). The vibraphone (GM 12) was built earlier (`research/vibraphone.md`,
`src/modalinst.cc`). The celesta has its own research file (`research/celesta.md`) and is fitted to a
recording. **The other six are not:** no literature search was made for them and nothing was
measured. Their numbers below are marked **[memory]** (general acoustics knowledge, to be checked
before it is relied on), **[calc]** (computed here from those) or **[est]** (a working guess, set so
the result measures plausibly). They are first forms, to be corrected by ear and by recordings.

## 1. The engine

One sounding piece per key: up to nine modes, each with its share under the mallet, how that share
changes as the mallet strays (new for every stroke), its loss, its sound at two microphones, and
(some) its push on a resonator's single air mode and a damper. The mallet is a mass on a contact
F = K δ^p, its force found each sample against the piece's own give, so a second stroke meets the
piece where it is.

- **Checked on the celesta:** a second blow 0.2 s after the first, moved through one period of the
  fundamental, changes the fundamental from +4.9 to −9.9 dB against a single blow, and the overtones'
  share by up to +11 dB **[calc, the model]**. Repeated notes therefore differ in spectrum.
- **A free bar moves no air on the whole** (its modes are orthogonal to the bar moving as a body)
  **[calc]**. What it radiates is its middle part against its ends: weak while the bar is short
  against the wavelength. The model takes the middle half's motion × min(1, k L / 3) for the
  symmetric modes, one half's × min(1, k L / 2) for the antisymmetric, and × min(1, k w) for the
  two faces **[est]**.

## 2. Glockenspiel (GM 10): G5–C8 as sounding

- Steel bars 9.5 mm thick, 32 mm wide narrowing to 25 mm **[memory]**; lengths from the uniform
  bar's f = 1.028 t √(E/ρ) / L²: 246 mm (G5) to 106 mm (C8) **[calc]**.
- Modes: the plain free bar's, 1 : 2.757 : 5.404 : 8.933, and the first twisting mode for strokes
  off the centre line (4.9 × f at G5, 2.1 × at C8) **[calc]**. No tuning of overtones and no
  resonators **[memory]**.
  (2026-12-04) The bars are thick for their length (t / L 0.038 at G5 to 0.088 at C8), so shear and
  the sections' turning lower the overtones: computed as Timoshenko beams (finite elements, steel,
  nu 0.29, Mindlin's shear factor) **[calc]**: 1 : 2.73 : 5.28 : 8.57 at G5, 1 : 2.69 : 5.09 : 8.04 at
  C7, 1 : 2.62 : 4.81 : 7.32 at C8, the bars ~2 % longer for their pitch. Fletcher & Rossing, *The
  Physics of Musical Instruments* (2nd ed., 1998) ch. 19.3, give a glockenspiel bar's modes as
  about 1 : 2.71 : 5.15 : 8.43 **[memory of the book]**, which the computed bars pass through near C7.
  The twisting mode with the rectangle's own torsion constant (Roark: J = w t³ (1/3 − 0.21 t/w
  (1 − (t/w)⁴/12))) and the section's full polar inertia (w t³ + w³ t)/12: ~0.86 × the thin strip's
  figure at t/w 0.3 **[calc]**. `PJ_GLOCK_TIMO` (1; 0 the thin bar's, as before).
- Loss: 2·10⁻⁴ of critical, a little more per mode, plus the rail's felt **[est]**: the model
  rings 5.9 s at G5, 1.8 s at G7.
- Mallet: 22 g, hard (K 1.5–4·10⁹ N/m^1.5) **[est]**. No dampers.

## 3. Marimba (GM 13): C2–C7

- Rosewood (900 kg/m³ **[memory]**), bars 60 cm × 68 mm to 19 cm × 40 mm, 22 mm thick **[memory]**,
  carved underneath so the second mode is two octaves over the first: modelled ratios 1 : 3.92 :
  9.24 : 16.3 **[memory]**. The shapes used are still the uniform bar's **[est]**.
  (2026-12-03) Only the long bars are tuned: Yoo et al. (2003), as quoted by La Favre
  (lafavre.us/tuning-marimba.htm), the second mode 4:1 from C2 to D5 (Malletech) or F5 (Yamaha),
  about 2.5 or 2.6 on the highest bars; the third 10:1 to C4 or C#4, under 5 or under 7 at the
  top; La Favre's own measured C2: 1 : 4.00 : 10.08 (torsion 1.56, 9.06). Built: the second
  held to D#5, falling to 2.6 at C7; the third held to C#4, falling to 6.0 (`PJ_MARIMBA_UNTUNED`).
- Struck at 0.38 of the length, ± 5 % from stroke to stroke **[est]**: the second mode has a node
  at the middle, so the place decides how much of the "fourth harmonic" sounds.
- Loss: 0.0025 of critical (Q ≈ 200), rising per mode **[est]**. A closed quarter-wave tube under
  each bar, loss 0.012 of critical, coupled so the fundamental dies 1.7 times faster than the bare
  bar's **[est]**: 6 s at C2, 0.9 s at C4, 0.2–0.3 s at the top.
- Mallets: 30 g yarn, K 3·10⁶ (bass) to 4·10⁷ (top) N/m^1.5 **[est]**.
- (2026-12-04, looked for decay data) US patent 4,411,187 (composite marimba bars) gives "a marimba bar has
  a variable decay period of two seconds to 1/50 second from the tenor C in the bass clef to C7" and "a
  xylophone ... approximately one second to 1/50 second", the decay period "the time for the amplitude to
  drop to one half" **[web, the patent's text]**: read literally (x10 for 60 dB) C3 would ring 20 s, beyond
  any marimba heard, so the figures are not a measurement to fit to; the top's 1/50 s (T60 ~0.2 s) agrees
  with the model's 0.2-0.3 s. Not adopted. Bork's measured bar-resonator decays (cited by later papers:
  the resonator raises the radiation and shortens the decay in proportion) were not reached.

## 4. Xylophone (GM 14): F4–C8 as sounding

- Rosewood, 38 cm to 13 cm, about 38 mm wide, 19 mm thick **[memory]**, tuned for a twelfth:
  1 : 3 : 6.1 : 9.9 **[memory]**. Struck at 0.36 of the length **[est]**.
- Loss 0.0045 of critical; short tubes (coupled for 1.3 times faster) **[est]**: 0.5 s at F4,
  0.2–0.4 s above. Mallets 20 g, hard: K 3–8·10⁸ **[est]**.
- Not modelled: the tube's own third harmonic, which lies on the bar's twelfth and is the usual
  reason given for this tuning **[memory]**.

## 5. Tubular bells (GM 15): C4–F5

(Superseded by research/tubular_bells.md, 2026-11-26: measured ratios, the hammer's two faces,
the stroke, damping, orchestration and jyrki-spectral tuning. Below: what the first model used.)

- Brass tubes 38 mm across, 1.5 mm wall **[memory]**. A free tube's bending modes lie nearly as the
  odd squares 9 : 25 : 49 : 81 : 121 : 169 … **[memory]**. No mode is at the pitch heard: the fourth,
  fifth and sixth lie as 2 : 2.99 : 4.17 and the ear hears the note an octave under the fourth
  **[memory]**. The model tunes the fourth mode to twice the key's pitch and takes nine modes
  (0.22, 0.62, 1.21, 2, 2.99, 4.17, 5.56, 7.14, 8.91 × the note). Lengths: 1.66 m (C4) to 1.02 m
  (F5) **[calc]**.
- Struck on the top end, where every mode moves fully; a 200 g rawhide hammer, K 4·10⁷ **[est]**.
- Loss 0.35 /s plus 0.5 /s per kHz **[est]**: about 8 s. Radiation rising with the tube's width
  against the wavelength, so the lowest modes are hardly heard **[est]**.
- Not modelled: the end plug's mass (which pulls 4 : 5 : 6 nearer 2 : 3 : 4), the damper pedal.

## 6. Music box (GM 11): C4–C8

- A steel comb's teeth, clamped at the root: 1 : 6.267 : 17.55 : 34.39 **[calc, the cantilever]**.
  Tooth masses 2.5 g (leaded bass) to 0.25 g **[est]**.
- Plucked, not struck: the pin bends the tooth and lets it go, so each mode starts from where the
  bending force held it; the pin slides off over about 0.5 ms, which the high modes are too quick
  to feel fully **[est]**.
- The tooth is far too small to be heard. Its root shakes the comb (each mode by its share of the
  tooth's mass moving one way: 0.78, 0.43, 0.25, 0.18 **[calc]**) and the comb the box, modelled
  as a rise to 300 Hz and a fall above 7 kHz **[est]**, plus four short box resonances for the
  pin's tick.
- Loss 8·10⁻⁴ of critical, more per mode **[est]**: 5 s at C4, 0.7 s at C7.

## 7. Hammered dulcimer (GM 16): G2–A6

- On the piano's engine (`PianoDesign`): courses of two strings (below G3) or three, plain steel
  0.5 mm thickening to 0.9 mm in the bass, 166 mm at D6 and 1.7 times longer per octave down (to
  1.2 m), the lowest overspun to hold 80 N **[est]**; struck at 0.14 of the length **[memory]**.
- Hammers: 2–3.5 g of wood faced with leather: the grand's felt stiffness × 6, no soft layer
  **[est]**. No dampers: every note rings into the next. Unisons 0.8–1.2 cents apart: the shimmer
  **[est]**.
- String losses: the grand's × 4.8 at the bottom falling to × 1.6 at the top, their rise with
  frequency × 2.2 falling to × 1, set by ear in two steps (the first form kept the grand's and
  rang 5.5 s to −30 dB at G4; the user then asked for about a second more than a shorter
  setting). Measured then (on the grand's board), to −30 dB: about 5 s in the lowest octave, 2–3 s in the middle,
  1.1–1.6 s at the top, uneven from note to note (the decay has two stages and the threshold
  falls in one or the other) **[est]**.
- The instrument (2026-12-03): a large chromatic concert hammered dulcimer, the body of the
  largest made now (Dusty Strings D650/D670, makers' pages: bottom rail 50", top rail 18", 23"
  deep, a box 4 1/4" thick, 25-27 lb; their range A1–E6, 4 1/2 octaves), its compass G2–A6 (51
  courses; one compass in the registry, the player and the board; the key table of levels keeps
  the General MIDI probe's 48–96 as played, its top three keys folded). Not a cimbalom: a
  Schunda concert cimbalom is larger (edges ~1.42 and 0.97 m, 0.75 m deep, Metropolitan Museum),
  stands on legs, has a damper pedal and cotton-wrapped hammers; its compass (D2/E2 to E6/A6)
  holds this one.
- **Its own box** (`tools/dulcimerboard.py` on `tools/pianoboard.py`, `src/dulcimerboard_data.h`):
  - the top: spruce 6 mm **[est: makers' 3/16–1/4 in]**, inside the rails and pin blocks a
    trapezoid 1.07 m (front) and 0.38 m (back) wide, 0.49 m deep: 0.33 m², 1.5 kg with its
    bridges; its grain along the rails; held at its rim; a 2 cm grid;
  - the treble bridge 2/5 of the way across (so its courses sound a fifth apart on its two sides,
    Christensen et al.: "the left or treble bridge typically splits the strings with a 2:3
    ratio"), 25 courses, right sides D4–D6, left A4–A6; each key stands where its sounding side
    is: D4–F5 right, F#5–A6 left; the bass bridge 9 cm in from the right edge, 19 courses G2–C#4;
    the courses evenly spaced 4.5–43.5 cm from the front **[est]**;
  - each bridge on a spruce brace glued to the top and the back ("fixed top"), together a bar as
    stiff as 1.8 × 4.2 cm of maple, 0.75 kg/m **[est]**; the back a second plate (6 mm birch
    plywood, 9.5/6 GPa) joined to the top through the braces; its sound at the microphones over
    the top half its motion **[est: it faces the stand]**;
  - the air: the braces part the 9 cm deep box into three chambers; the left and the middle one
    each a rose 7.6 cm across, half of it open **[est]**: each chamber a spring on the top and
    the back over it, each rose's air a mass, solved with the plates (one degree of freedom
    each) and radiating at the rose. Alone they would be 105 and 95 Hz; coupled, the box's
    lowest resonances are 79 and 95 Hz (both breathing through the roses), then 137, 182, 221,
    248, 264, 286 Hz from the plates;
  - radiation: the patches' own (12 cm squares) up to 260 Hz, full from 900 Hz. Christensen,
    Gee, Anderson and Wall, "Modal response and sound radiation from a hammered dulcimer", Proc.
    Meetings on Acoustics 14, 035001 (2012; a 16/15 of Baltic birch, 105.5 × 43 cm, six sound
    holes): under 260 Hz the plate modes radiate poorly, about 20 dB under the rest (its D3's
    fundamental 20 dB under its second partial), the cleanest at 189 Hz with an almost mirror
    mode at 220, top and back coupled; the sound holes the main radiators from ~260 Hz to
    ~900 Hz (chamber Helmholtz estimates 218, 262, 315 Hz); the plates again above. Canfield and
    Rossing (ASA 127, 1994, 5pMU3; Canfield's NIU thesis 1996): four dulcimers, nodal lines along
    the bridges in most modes; the soundboard and the back "quite independently" in theirs.
    Here the lowest structural pair (137, 182 Hz) lies under the measured instrument's (189,
    220 Hz), as a larger top should;
  - the bridges' impedance (median |Z|): 440–3600 kg/s under 200 Hz, 300–2000 at 400–1000 Hz,
    ~2000–3000 above 1 kHz; least at the front of the bass bridge and the bottom of the treble
    bridge's right side (G2, D4), most at the back rail (C#4, A6);
  - the microphones: the grand's crossed pair 70 cm over the middle of the top, between the
    bridges (`PJ_DULCIMER_MICX`, `MICY`, `MICZ`, `MICPAT`); `PJ_DULCIMER_GRANDBOARD=1`: the
    grand's board and microphones as before. Open: the back as its own radiator, the strings'
    downbearing on the top, the stand.
- With it (the same strings and hammers), measured: the sound ~9 dB quieter at the same blow
  (trim +16 → +26.2 dB: a sixth of the grand's area, a poor radiator under its coincidence,
  ~2 kHz along the grain of 6 mm spruce); against the grand's board, the scale and chords
  level-matched: −15 dB at 63 Hz, −5 at 125, ±2 from 250 Hz to 2 kHz, +3–9 dB at 4–8 kHz. Key
  to key, untrimmed: a scatter of 3.9 dB about a smooth trend (2.8 on the grand's board), most
  in the bass, whose fundamentals the box hardly radiates; the key table refitted (shape against
  the SoundFonts 2.9 dB rms, was 2.7; fonts' own spread 3.5). Pitch: the bridges' give moves
  some keys up to +13 c from their tuning (F3–G#3; the strings are tuned alone), open. Decay to
  −30 dB: G2–F#3 3.8 s (2.2–5.0), G3–F#4 2.6 s, G4–F#5 2.2 s, G5–A6 1.2 s (0.3–2.3): about as
  before. Random playing: 13.5 % of a core (was 22.8 %: 37 courses out of the compass no longer
  computed; `PJ_DULCIMER_ALLKEYS=1` builds all 88 as before).

## 8. Checks (`tools/test.py`, celesta())

In tune within 10 cents (the bells: their fourth mode an octave over the note, within 5); 10 s of
random playing stable; the bars 0.5–0.9 % of a core.

## 9. What is owed

A literature and recordings pass for each of the six, as the celesta had: measured bar dimensions
and mode ratios (marimba and xylophone bars are not uniform, so their shapes and masses are
wrong in detail), decay times, mallet contact times, and the levels across each compass, which are
set here only so that the registers measure roughly even.

(2026-12-05) The bars computed: tools/barshape.py writes src/barshape_data.h (as tools/vibbar.py the vibraphone's):
glockenspiel (uniform steel), xylophone (rosewood, arched for 1 : 3 : 6 to D#5, 1 : 3 to F6) and marimba (1 : 4 : 10
to C#4, 1 : 4 to D#5) as Timoshenko beams, their shapes at the stroke, torsion, cords, and sound by the Rayleigh
integral with the edge's short circuit **[calc]**; rosewood E 22 GPa, 960 kg/m^3, G E/14 **[memory]**. On by default
for the glockenspiel and the xylophone (`PJ_BARS_COMPUTED`), off for the marimba (`PJ_MARIMBA_COMPUTED`: its top octave
7 dB quieter, its approved key row could not follow). weaknesses.md 5.2.
