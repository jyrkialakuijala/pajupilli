# The church organs

Working notes for reworking the organ. The model's background is in
`research/church_organ.md` and `research/organ_room_coupling.md`. The code is in
`src/organ.cc`, `organ.h`, `organpipe.h` (flues), `organreed.h` (reeds),
`organroom.h` (each pipe's early paths), `organnave.h` (late field),
`organwind.h` and `organplan.cc` (registration in `-play`).

## Two organs

`-organ large` is the default. `-organ janakkala` selects the second one. The tuning
is separate: `-tuning NAME` works on either organ. `-play` prints the organ, its
tuning and its size.

| Organ | Stops | Ranks | Modelled pipes | Divisions |
|---|---|---|---|---|
| large | 53 | 69 | 3762 | Hauptwerk, Schwellwerk, Positiv, Pedal |
| after Janakkala | 40 | 57 | 3068 | Rückpositiv, Hauptwerk, Brustwerk, Pedal |

Both live in the one `kStops` table. Janakkala's tokens start with `j_`, and
`ofThisOrgan()` selects a rank by that prefix. Its `-play` registrations are the
`kJan*` ladders in `organplan.cc` (eight levels, ppp to fff). The organ-crescendo
instrument always uses the large organ's stops, because its roller names them.

## Janakkala: what is sourced and what is assumed

Source: [Suomen urut, Janakkalan kirkko](https://suomenurut.fi/janakkala/janakkalan-kirkko/).
Martti Porthan, opus 11, 1993, 40/III, disposition by Martti and Olli Porthan,
North German baroque with Stade St. Cosmae as the model. The church's site calls it
fully mechanical. Replacement pipes from 2000 allow meantone on some stops.

| I RP | II HW | III BW< | Pedal |
|---|---|---|---|
| Principal 8' | Quintadena 16' | Gedackt 8' | Principal 16' |
| Gedackt 8' | Principal 8' | Querflöt 8' | Sub-Baß 16' |
| Quintadena 8' | Rohrflöt 8' | Gedacktflöt 4' | Octav 8' |
| Octav 4' | Octav 4' | Octav 2' | Octav 4' |
| Rohrflöt 4' | Flöt 4' | Sedetz 1' | Nachthorn 2' |
| Waltflöt 2' | Nassat 3' | Tertia 2x | Mixtur 4x |
| Sieflöt 1 1/3' | Octav 2' | Scharff 3x | Posaun 16' |
| Sesquialter 2x | Mixtur 5x | Krumphorn 8' | Dulcian 16' |
| Scharff 4x | Cimbel 3x | Schalmey 4' | Trommet 8' |
| Dulcian 16' | Trommet 16' | | |
| Trechter Regal 8' | Trommet 8' | | |

The page also lists couplers RP/HW, BW/HW, RP/Ped, HW/Ped, BW/Ped, a tremolo for
the whole organ, and a Nachtigall. None of these are specific to this model yet.

**Assumed, because the source does not say:**
- Mixture, Scharff, Cimbel, Sesquialter and Tertia compositions are typical ones.
- Compass, wind pressure, pitch, temperament, total pipes and the church's
  dimensions are unknown. The model keeps the large organ's compass and its church.
- "BW<" is treated as enclosed, so the Brustwerk sits in the swell boxes. Their
  position above the main case is not a true Brustwerk position.
- Querflöt "C-h0 komb. Ged." is a stopped rank below c1 and its own flute above.
  The real organ shares those pipes, so the model's count includes 24 extra.
- The RP Principal's "C-H komb I Pr. 8'" is not modelled. It is a full rank.
- Quintadenas have their own voicing since 2026-12-04: the stopped pipe with its twelfth
  7-10 dB (8') and 1-7 dB (16') under the fundamental (`PJ_ORGAN_QUINTADENA`; 0: the
  stopped-wood voicing, the twelfth ~20 dB under). The Dulcians are short-resonator reeds
  (`PJ_ORGAN_DULCIAN`). See "Voices of their own" below.
- Trechter Regal and Schalmey use the oboe family.
- Regulation (2026-12-03): each stop measured alone at three keys against the
  Hauptwerk's Principal 8' (A-weighted) and set to its nearest large-organ stop's
  balance against that organ's Principal 8' (within 1 dB; `src/organ.cc`, the
  regulation table's comment names the pairs). The largest moves: Krumphorn +9.3 dB,
  Sesquialter +6.9, Gedacktflöt 4' +6.2, Rückpositiv Principal -5.1, Cimbel -4.3.
  The Pedal Dulcian 16', 29 dB under the Posaun when copied, sits at the Principal
  16''s level. Still to be judged by ear.

Not done: couplers, the Nachtigall, a Janakkala-sized room.

## Voices of their own, and the Rückpositiv's case (2026-12-04)

Stops that had borrowed a family's voicing have their own where the literature says they differ
(research/church_organ.md §3b, sources there): the Flûte harmonique (its modes stretched off the
harmonics by the hole and the double length: the 2nd under the 3rd, the 4th far down), the Gemshorn
(conical: weak evens, clear odds), the Salicional (0.6 of the way from the Principal to the Gamba),
the Violonbass (a string from its own bottom; before, the Gamba's bass bridge made its lower octave a
Principal), the Quintadenas (the twelfth near the fundamental), the Dulcians (a short resonator's
band, buzzy), the French Trompette and Clairon (brighter bass), the Trompette en chamade (brightest).
The Blockflöte stays the open flute, the Posaune, Trompete and Klarine the trumpet: right for them.
Each re-regulated to keep its balance (K-weighted alone at the regulation's keys). Knobs, each 0 for
the old voice and level: `PJ_ORGAN_HARMFLUTE`, `PJ_ORGAN_GEMSHORN`, `PJ_ORGAN_SALICIONAL`,
`PJ_ORGAN_VIOLON`, `PJ_ORGAN_QUINTADENA`, `PJ_ORGAN_DULCIAN`, `PJ_ORGAN_FRENCHREED`,
`PJ_ORGAN_CHAMADE`.

The Rückpositiv's case (`PJ_ORGAN_RPCASE`; 0: the placeholder): 2.8 m wide, 3.1 m high, 1.1 m deep,
hung on the gallery's parapet in front of the rail (its lower case below the gallery's floor, its
chest at the floor's level, the mouths at 7.6 m), the organist's bench between it and the main case.
Its ranks stand within it, row 0 at the front to the last at the back, ~7 cm apart (before, rows 0.12
m apart reached 1.6 m behind a 0.7 m deep box and were clamped to its back: one depth for the box's
modes and the paths from the fourth row back). Now each row its own depth: at middle C the direct
paths fall from 0.43 (front) to 0.20 (back), the reflections from 0.34 to 0.06 (the back rows see the
vault and the floor only through the case's front). The Trompette en chamade lies horizontally on the
case's front below the façade, its bells 0.6-1.2 m out over the rail, aimed along its resonators into
the nave (`PJ_CHAMADE_LOBE`), only a tenth of its sound in the case's field (`PJ_CHAMADE_FIELD`).
Every Positiv stop of both organs re-regulated in it to keep its balance where it is heard: dry
first (the back rows' dry level had been 1-3 dB under, the chamade's 12 dB: its old trims had made
up for that), then in the church (-play, each alone on 37 keys, K-weighted, against itself before:
the Dulcian -5.7 dB and the chamade -5.0 there, the back rows' reflections weaker, the Dulcian's short
resonators now inside the case where its long tops had stood above it in the open); net trims +1.9
.. -2.4 dB, the chamade -7.2 (its bells' own paths), the Dulcians +3.3/+3.4. So in a dry `-seq`
render the chamade is ~5 dB louder against the Principal than before, in the church as before.

### Temperaments

`-tuning NAME` sets the tuning on either organ, with A kept at 440 Hz. The two
`jyrki-*` tunings are adaptive: equal temperament with held notes drawn towards just
intervals. Every other tuning turns that off. Mutations stay pure against their key.
`temperamentCents()` holds the definitions.

| NAME | Definition (fifths of the circle from C) |
|---|---|
| `jyrki-spectral` | adaptive, by where the sounding pipes' partials meet (default) |
| `jyrki-heuristic` | adaptive, by a table of how much each interval (3rds, 6ths, 7ths ...) matters |
| `tet12` | plain 12-tone equal temperament, nothing retuned |
| `meantone` | quarter-comma, chain Eb to G#, wolf G#-Eb |
| `kirnberger3` | C-G-D-A-E each 1/4 syntonic comma narrow, F#-C# narrow by the schisma, the rest pure |
| `neidhardt` | 1724 "für eine große Stadt": C-G, G-D, D-A 1/6 Pythagorean comma; A-E, B-F#, F#-C#, C#-G#, Eb-Bb, Bb-F 1/12; E-B, G#-Eb, F-C pure |
| `lehman` | Bradley Lehman's reading of the WTC title page: F-C-G-D-A-E 1/6 narrow; E-B-F#-C# pure; C#-G#-D#-A# 1/12 narrow; A#-F 1/12 wide |

- Only meantone is an option on the real organ, through replacement pipes for *some*
  stops. The source does not say which, so the model retunes all of them.
- Pieces that need Ab or D# meet the meantone wolf. `PJ_ORGAN_MEANTONE_LOW=-4` gives
  Ab in place of G#, which suits C minor such as BWV 549.
- Lehman's reading is a contested hypothesis (Early Music, 2005, with replies in 2006).
- Neidhardt published several schemes and renamed them in 1732. This is the 1724 one.

Sources: [CBH, Neidhardt große Stadt](https://www.hpschd.nu/tech/tmp/neidhardt-gs.html),
[Wikipedia, Kirnberger temperament](https://en.wikipedia.org/wiki/Kirnberger_temperament),
[Amiot on Bach's temperament](https://www.mtosmt.org/issues/mto.09.15.2/mto.09.15.2.amiot.php).

## The church's shape

The nave is 50 m long, 18.3 m wide and 21.5 m high (19 673 m^3), the user's choice. It
replaced 50 x 20 x 20 m, whose equal width and height stacked modes and made reflections
coincide. The volume is nearly the same, so the reverberation times are unchanged.

**Side aisles** (`PJ_ORGAN_AISLES`, 1; 0 for flat walls). The side walls are arcades before
aisles about 6 m deep. The piers return part of a side reflection at once. The rest of a
first-order reflection comes back through the arches as two later, darker arrivals
(about 25-40 ms later), different for each source and microphone. Second-order paths
only lose a little at the piers.

**The rear wall.** The early paths have no east wall, so there is no discrete slap-back
from it (about 290 ms round trip). That energy is part of the diffuse late field.

**Not built:** a coupled chamber behind the altar, for a double-slope decay. The organ
should keep speaking directly into the nave, with the chamber catching and returning
the late sound through a wide opening. A deep apse should be faceted to avoid focusing.

### Janakkala's real church (not modelled yet)

Notes the user supplied, not independently checked: St. Lawrence, a cruciform stone
church of about 750 m^2 seating about 650. The medieval nave (1510-1520) is about 29 x
10 m inside. Transepts were added in 1848-1849, when the brick vaults were replaced by a
wooden barrel vault. The organ is in the west arm, the altar in the east, and a
half-octagon sacristy stands outside the east wall. The height and volume are not given.
Both organs still play in the one nave above. A real Janakkala room needs a room per
organ, a cruciform shape, a wooden vault, and the case re-laid to fit, since the
current case reaches 15.8 m.

## Listening and rendering pitfalls

- **`-seq` is dry.** It skips the church's early paths and the nave, so never judge
  room effects from it. Render through `-play` instead.
- **Solo a stop in the church** with `PJ_ORGAN_ONLY=<stop> pajupilli -play f.mid -o x.wav`.
  It overrides every registration the plan draws.
- Rendering is numerically chaotic. A small code change alters the waveform while
  the spectrum stays the same, so compare by bands and not sample by sample.
- `make test` runs `python3 -I`; `organ_stops` puts `tools/` on the path before it imports
  `levels`, so it runs there too (checked 2026-12-04; the old `No module named 'levels'` is gone).

## The pedal's octave in `-play` (was an open bug)

Plan-driven `-play` sends a file's pedal keys unchanged, while the Pedal's pipes
start at key 36. BWV 549's pedal track spans keys 24 to 48, so from the code 89 of
its 250 notes have no pipe and stay silent. Raising it an octave fits them all but
moves the opening from 32.7 Hz to 65 Hz on the 16' stops. The keyboard-zone mode
(`organ-88`) already adds that octave.**Decided 2026-12-04 (the owner: "raise if needed"):** a pedal track
with a key under C2 is the 16' stops' sounding pitch, so `-play` raises the whole track an octave,
once for the piece (said in the log); a track that fits stays. A key still over G4 after it plays an
octave down and is reported. BWV 549: 89 silent notes -> 0, no folds. `PJ_ORGAN_PEDALUP=0`: as before.

## Attack puffs

Each flue pipe's puff has its own aimed source at its own mouth
(`PJ_ORGAN_PUFFPATH`, `PJ_ORGAN_PUFFLOBE`), yawed up to 55 degrees and pitched up to
20 degrees by a hash of stop and key. It also feeds the nave by enclosure.
`PJ_PEDAL_PUFF_DB` (-3) lowers the pedal flues' puffs.

## The Posaune's attack

A reed has no puff generator. Its "puff" is the tongue starting to speak. It is about
20 dB louder than the Principalbass at peak. These apply to `posaune16` and
`j_p_posaun16`, over roughly the first 200 ms of each note, and leave the settled
tone unchanged:

| Knob | Default | Meaning |
|---|---|---|
| `PJ_POSAUNE_ATTACK_DB` | -2 | level of the attack |
| `PJ_POSAUNE_DARK_DB`, `_DARK_HZ` | -8, 500 | shelf on the attack's highs |
| `PJ_POSAUNE_COLOR_DB` | 2.5 | each pipe's own peak or dip and tilt |
| `PJ_POSAUNE_ATTACK_MS`, `_ATTACK_FADE` | 170, 60 | hold and fade of the shaping |
| `PJ_POSAUNE_OPEN` | 0.6 | share of the attack leaving from the open tower front |

Why `_OPEN` exists: from inside a pedal tower the case and the gallery's edge
diffract the wall and floor reflections to 15-29 dB under the direct sound. Each
image path also passes a 300 Hz high-pass per reflection order, which removes much
of a pedal attack's energy from them. That filter is unchanged.

### The release puff

After key-up the Posaune's 4-12 kHz band swelled 8-12 dB over the held note for about
100 ms. The cause was the reed's turbulence term: it stayed a fixed share of the flow
while the tongue stopped beating and the gap stood open. Without the noise the band
falls 24-40 dB instead, and more Newton iterations changed nothing, so it is not a
solver artefact.

The release now has hysteresis between order and turbulence. While the wind dies the
flow stays organised: the turbulence follows (foot / chest pressure) to the power
`PJ_POSAUNE_RELNOISE` (4) downward and cannot rise again during the release. A new
press rebuilds it over about 20 ms. `PJ_POSAUNE_RELDAMP` (200, chosen by ear together with the hysteresis) damps the tongue as the
pallet closes, which removes a late swell on keys 55 and up and the low band's bump.
Janakkala's Posaun has its own knob, `PJ_JPOSAUN_RELDAMP` (also 200). Against 60 it lowers the
band under 250 Hz by about 2 dB at 20-40 ms after key-up with the same decay time.
From 600 up the overdamped tongue stays open: the note takes up to 100 ms longer to
fall 40 dB and the 250-1000 Hz band rings longer.
`PJ_POSAUNE_CLOSE` (0.5) halves the airflow's closing time. Below about 0.35 the low
band stops improving. `RELNOISE=0 RELDAMP=0 CLOSE=1` restores the old release.

**The other reeds (2026-12-04).** Measured alone (`-seq`), 17 of the 22 reed stops of
both organs had the same swell: C2 of every 8' and 16' +9.7 to +15.5 dB for 75-130 ms,
C3 of the 16's +6 to +12 dB, the Contra Posaune 32' at every key (+5 to +14 dB, 60-175
ms); the pedal's 8' and 4' and the Schalmey's top had smaller late bumps (+3 to +5 dB,
25-60 ms). Every reed now takes the same hysteresis (`PJ_REED_RELNOISE`, 4) and a
lighter tongue damping at the release, `PJ_REED_RELDAMP` (20) times its own damping:
with the tongues' Q of 20 that is a damping ratio of about 0.5 (the Posaune's 200 is
about 5x critical). 20 is the least that removed the late bumps; 50 and 200 gave the
same peaks and shortened the tails further. The closing time is unchanged
(`PJ_REED_CLOSE`, 1). `PJ_REED_RELDAMPEXP` scales the damping by (65.4 Hz / f)^exp
(default 0, because the tongue's own damping already follows its pitch). After the
change, no stop or key rises more than +3.3 dB over the held note for more than 20 ms
after key-up; that matches the Posaune's own +3.6 dB for 5-10 ms. The tails are
shorter: the 100-1000 Hz band falls 40 dB 30-90 ms sooner on most keys, and 10-60 ms
later on a few top keys (the Oboe, Trompette, Clairon and Krumphorn), where the
damped tongue stays open. The Posaunes are unchanged. `PJ_REED_RELEASE=0` restores the
old release for the other reeds.

The Posaune's top key (67) reaches 70 % of its held level in 212 ms because of its
attack shaping, not its reed. With `ATTACK_DB`, `DARK_DB` and `COLOR_DB` all at 0 it
takes 130 ms. The -2 dB alone gives 188 ms and the -8 dB shelf alone 186; together
they keep it under 70 % until about 40 ms into the fade that follows the 170 ms hold.

## The pipes' own numerics (2026-12-04)

- **The jet's delay line.** Its length was the power of two at or above 2.5 tau + 8,
  but a jet slowed by a nearly empty foot asks for up to tau / 0.35 (and more under a
  sagging wind). On the keys where tau sits just under a power of two (at 8' pitch:
  C1, B1, C2, B2, C3, C4, and more of their neighbours when the wind sags) the read
  wrapped round to a few samples back. That happened in the attack's first
  millisecond and through nearly all of the release, and the Principal's release
  pitch swung by 25-50 c (sd) with its tail sharp. The line now covers
  tau / 0.35 x (1 + windTau) / 0.9 and the read is clamped inside it
  (`PJ_ORGAN_JETLINE=0` restores the old line). Held notes are unchanged within
  0.02 dB and 0.01 c. The wrapped read had also sped up those keys' speech: the
  Principal's middle C now reaches 70 % in 92 ms (was 87) and its 8' C in 245 ms (was
  242). The organ test's 90 ms limit for middle C fails by 2 ms; the recorded Montre
  interpolates to about 86 ms there. (2026-12-04, with the jet's own chiff: 77 ms, 8' C 202 ms; the
  test passes.)
- **The smallest pipes** (above 2.5 kHz at 2x, above 6 kHz at 4x). Their breath and
  puff filters had per-sample coefficients, so a 2x pipe's breath sat an octave higher
  than its 1x neighbour's and a 4x pipe's two octaves higher, 3-6 dB softer. They now
  keep the 1x pipes' corners in Hz, noise per Hz and differencing slope
  (`PJ_ORGAN_OSNOISE=0` restores the old ones). The Superoctave 2's breath floor at
  2x and 4x is within 1 dB of its 1x keys from 250 Hz to 16 kHz. Their output now
  comes down through `src/decimator.h`, where it had been a plain average of 2 or 4
  samples. That applies to the mouth, the top and the puff, in play and in
  calibration alike. Folded harmonics below 20 kHz fall from -29..-43 dB to
  -68..-102 dB re the fundamental. It costs about 9 % more instructions with the
  mixtures drawn. The low-pass is flat to 20 kHz and 80 dB down from the output's
  Nyquist, 24 kHz (`PJ_ORGAN_DECIM` 2; `PJ_ORGAN_DECIM_TW`, 4000 Hz, the transition's
  width): 123 taps at 2x, 243 at 4x, 0.63 ms. Its first version (`PJ_ORGAN_DECIM=1`)
  was 80 dB down only from 28 kHz, so what lay at 24-28 kHz folded into 20-24 kHz:
  the Superoctave 2's harmonics there came back at -29 dB (C7: the 3rd harmonic of
  8.37 kHz at 22.9 kHz), -40 (G6), -48 (C6), -63 (E6), -77 dB (E5) re the fundamental;
  now -91..-114 dB (a plenum's top chord: its strongest line above 20 kHz -28 -> -33 dB,
  the rest being real harmonics below 24 kHz). It costs +2.5 % instructions over the
  first version with the Principal, Octave, Superoctave, Mixtur and Cymbel drawn.
  `PJ_ORGAN_DECIM=0` restores the average.
- **The jet's own octave-first onset** (`PJ_PRIN_LEAD`, still 0). Measured, it changes
  nothing: the chiff off, LEAD 0.5 or 1 moves the octave's arrival by 2 ms or less and
  adds no overshoot, even with the foot 2-4x slower. A slow jet favours the octave
  only near a speed of about 0.4, which the foot passes in about 3 ms, and the
  octave's mode needs 18-36 ms to ring up. A jet-made onset would need a foot that
  lingers at low pressure (the toe's restriction, the foot's volume, the pallet's
  opening profile). The drawn chiff stays. (2026-12-04: replaced by the edge tone and the slow
  jet: "The chiff from the jet" below.)

## The chiff from the jet, and the chimney as a tube (2026-12-04)

**The chiff** (`PJ_ORGAN_JETCHIFF`, 1; 0 restores the drawn chiff to the bit). The old chiff drove the first
overtone's mode `1 + chiff` times harder, fading over `chiffTime`. That was a weight drawn on the
attack. Now two things in the jet make the chiff (`src/organpipe.h`, MANUAL "The chiff made by the jet"):
- **The edge tone.** The lip's field from the jet's swing deflects the jet at the flue and travels back
  with it. Its stage sweeps with the jet's speed v: 3 v x the pitch for open pipes, 2 v for stopped.
  It rings the modes it passes: the octave at v = 2/3, or the twelfth through the stage's third at
  v = 1/2. It fades by itself as the column's flow saturates the jet.
- **The slow jet.** The loop's gain is higher while the foot fills: receptivity ~ v^-0.5 and growth
  exp(0.5 (1/v - 1)). Nothing changes at the voiced speed.

Why the jet's own octave-first onset (`PJ_PRIN_LEAD`) did nothing: its window lasts only ~3 ms, and that
still holds. What makes the chiff here is the edge tone: it drives the modes with the whole jet's flow,
not with the column's weak early flow.

Measured, each key rendered alone, the lead of the overtone over its steady ratio and the time to 70 %:

| | before (drawn) | after |
|---|---|---|
| Principal 8′ C2, C3, C4, C5, C6 | +0.6 +1.4 +2.8 +4.3 +5.8 dB; 245 151 92 59 45 ms | +7.9 +1.0 +2.5 +3.3 +1.9 dB; 202 122 77 49 38 ms |
| Gedackt 8′ twelfth, same keys | +4.7 +2.7 +2.0 +2.7 +1.1 dB; 127 97 93 89 80 ms | +0.8 +2.1 +1.7 +1.7 +0.9 dB; 130 90 69 64 43 ms |
| Small stops G5-F#6 (test) | Waldflöte 2′ +6.5, Superoctave 2′ +3.8, Gedacktflöte 4′ +3.6 dB | +11.4, +7.7, +3.7 dB |

The recorded Montre's octave leads by -3 .. +10 dB, the Bourdon's twelfth by +2 .. +6, the Octavin's by
5 .. 11 dB. Middle C on the Principal now reaches 70 % in 77 ms (the test's limit is 90, the Montre
~86). Steady harmonics within 1 dB.

What differs from the drawn chiff: the leads scatter from key to key (sd 3-9 dB on the small stops) and
from press to press, as the edge tone and the mouth tones grow from the jet's noise. The tuning was
scanned on our renders only. Edge gains above ~1.2 (open) or below ~0.7 (stopped) let some keys start
on their octave or twelfth for 100-300 ms, i.e. overblown. 0.9 showed none on the keys scanned, but that
margin is not large. The small pipes needed their own factor (`PJ_SMALL_EDGE*`), as the drawn chiff
did. The 2 kHz step in `driveNorm` (src/organ.cc) shows up as a step in the edge tone's strength,
softened by `PJ_JET_EDGEDRIVE`. Not heard yet.

**The chimney** (`PJ_ROHR_TUBE`, 1; 0: the Gaussian lift and the even modes at `PJ_ROHR_EVEN`). The
Rohrflöte, the Rohrgedackt and Janakkala's Rohrflöts are now a stopped body with an open tube through
the stopper. Their resonances come from two lossless lines (the mouth end open, the chimney's top open).
For each resonance: its share of the mouth's admittance against a plain stopped pipe's, P (its modal
mass), and its flow out of the top. The chimney's length is set so that a resonance lands on the 5th
harmonic: its own half-wave at ~4.78 x the pitch (for a chimney 0.25 of the body's diameter). It is
~0.38 of the body's length, and it raises the fundamental ~6 % over the bare body's. The resonances fall
at 1, 2.78, 4.44, 5.00, 6.54, 8.33 ... x, P 0.92, 0.96, 0.63, 0.43, 0.96 ... The chimney's top radiates
as a source of its own; its radiation loss lowers each mode's Q by the body's scale.

What the lines say, and what the old weights did not:
- The 3rd and 7th resonances lie off their harmonics, so the twelfth is weaker than a Gedackt's (-21/-24
  against -16/-22 at C2/C4).
- The 5th is on its resonance but at half a plain mode's share. Alone it sat ~3 dB under the Gedackt's.
- At a stopped pipe's even harmonics the admittance is no longer zero. But the stopped pipe's
  symmetric jet makes almost no even harmonics, so the octave stayed at the Gedackt's.

So the tube is voiced as a metal chimney flute's would be (`PJ_ROHR_BFRAC` 0.12, the languid set a
little against the swing; `PJ_ROHR_BRIGHT` 0.6; `PJ_ROHR_TUBEROLL` 6). At C2/C4: the octave -34/-32 dB
(old drawn -47/-34), the 5th -24/-30 (-18/-23), the 4th -46/-43 (-47/-41). Not built: the chimney
reaching inside the body, the junction's own inertance (it is in the effective length), the cap's
losses. No published Rohrflöte spectrum with its chimney's dimensions was found to check against.

## The box's field over its whole opening (2026-12-04)

Every enclosure (the swell boxes, the Positiv's halves, the Hauptwerk's case, the façade, the pedal
towers: `src/organbox.h`) sent its field out as the four lines' sum at one point of its opening,
added to each pipe's direct sound. Four lines make a sparse, peaky field; at one point it can stand
as strong as the direct sound and opposite to it, and some keys were dead: the Flöte 4' C6 16.2 dB
under its neighbours, the Flûte harmonique's C6 9.6; and the Gamba's attacks scooped (C3 -65 c at
-10 dB, over 10 c for 53 ms; E3 a dip to -66 c at 126 ms). A real opening is many wavelengths wide
and its field diffuse across it: towards the listener it adds up coherently only below fc = c / (2
sqrt(area)) (57-83 Hz for these openings), above that as its correlated patches, a share falling as
fc / f. So now (`PJ_ORGAN_BOXFIELD`, 0: the one point, as before; the same output to -160 dB, float
rounding): only that share (a one-pole at fc) joins the pipes' direct sound and the opening's paths;
the rest, the same power, is a diffuse source of its own. In the church it enters the nave's late
field on its own input (a direction in its lines orthogonal to the organ's, its own predelay and
diffusers: the two add as powers, `OrganNave::addDiffuse`); elsewhere (another room, `-seq`) it goes
to the two microphones as two readouts of the lines orthogonal to the sum (two places on the opening).
The jets hear the field at their mouths as before, so the calibration is unchanged.

Measured (dry, each stop alone, each key against its neighbours' median): the Flöte 4' C6 -16.2 ->
+2.9 dB, its worst key C3-C7 -5.5 (none under -6; the spread rms 3.2 -> 2.3 dB); the Flûte
harmonique's C6 -9.6 -> -0.1 (worst -6.4, at A5); the Gedackt 8', Gamba, Oboe, Rohrgedackt and
Gedacktflöte as even as before or more (rms 0.3-1.8 dB). The Gamba's attacks: C3 at most +13 c, over
10 c for 9 ms; D3 -29 c for 28 ms (the pipe alone -26 c, 23 ms); E3 -52 c at its first frame, 9 ms.
Every stop of both organs was then re-regulated to its old level in the church (`-play`, alone, 37
keys C3-C6, the Pedal's 25 C2-C4, K-weighted, the dB mean against the one-point field): 37 stops
moved by 0.2-1.2 dB (the Plein jeu +1.1, Janakkala's Nassat -1.2 and Brustwerk Octav 2' -1.05),
checked after: within 0.01 dB. Cost: +0.5 % instructions for a swell chord in the church. In the
church a held flute key's level still scatters +-5 dB key to key, the same with the box's field
out of the output or the early sound off: that is the nave's late field at the two microphones (a
pure tone in a reverberant room), not the box. In a dry `-seq` render (mono) the two readouts of
the rest still comb a little (the Flûte harmonique's A5 -6.4 dB). Not heard yet.

(Found on the way: a registration naming the Sesquialtera hung `-play`: the presets expanded by
find-and-replace until none was left, and the preset `sesquialtera` holds the stop of its name;
now token by token, once, as `PJ_ORGAN_STOPS` does. Since 2026-12-22 the name in a
list of stops is the stop; alone, the registration.)

## The wind, the couplers and the controllers (2026-12-04)

**The tremulant** is a vent in the division's reservoir, thrown open by a small pneumatic motor
(research §4a.4): a bellows filled from the reservoir through a hole trips the vent open at 0.85 of
the working pressure and empties through it; at 0.4 the vent shuts. Nothing sets its rate or depth
but the motor and the wind: alone (the swell's Gedackt C5) 5.43 Hz, 9 % p-p, the chest's mean 4 %
low; under a full swell (12 stops, 6 keys, 44 L/s) 5.30 Hz and 12 % p-p. A wind starved below the
trip stops it. Knobs: `PJ_TREM_VENT` (0: the old beater, a sine of 5.5 Hz, `PJ_TREM_DEPTH` litres),
`PJ_TREM_VENTG` (340 L/s), `PJ_TREM_RATE` (5.5 Hz unloaded; the Positiv's x1.05, its vent x0.7).

**The tremulant in `-play`, and its rate by the beat** (2026-12-04, the owner's choice). The plan
draws the tremulant as the repertoire does (research §6.1a, the owner's guide): a slow cantus firmus
(to 90 bpm) takes the gentle one (the tremblant doux, its vent x0.6: the swell's chest 5.9 % p-p, the
Positiv's and the pedal's steady, 0.5 %) on the melody's manual; Janakkala has one tremolo for the
whole organ (its page), so there every division trembles in one phase with the Hauptwerk's motor
(6.3 % p-p each; that motor, filling from a wind all four vents draw on, ran 4.49 Hz for 5.5 asked:
asked x1.22, 5.46 Hz); Janakkala's meditative flute takes it in a thin texture (four notes at most).
Never with the Voix céleste (its ranks beat already), a plenum, the grand choeur or a trio. Its rate:
an organist's speed knob, set once for the piece to the subdivision of the beat nearest the motor's
own rate (eighths, triplet eighths, sixteenths, sextuplets; within 10 %, else its own): 120 bpm:
6.00 Hz (triplet eighths), 80: 5.33 (sixteenths), 100: 5.00 (triplet eighths), 66 and 145: its own.
Only the rate: the motor's phase stays free, a big chord still slows it, so it drifts against the beat
as a real one does (asked x1.017 for the pipes' draw: 6.00 asked ran 5.97-6.00 Hz). A real tempo
change (holding 8 s, not in the piece's last 8 s: the closing ritardando) sets it again. Knobs in
MANUAL. Not heard yet.

**The pallet box** (`PJ_WIND_BOX`, 0: none): each regulator feeds its division's chest through a
conveyance (an inertance) into ~0.7 m³ of air (~19 Hz, `PJ_WIND_BOXHZ`, `PJ_WIND_BOXZ`), a
concussion bellows damping it; the pedal's box 2.5x. Keys opening draw on it before the
conveyance's air moves: a hymn plenum chord dipped it 0.16 % for ~20 ms, one note 0.01 % (now
more, by its channels: below); the full
organ's sag is the blower's as before (9.9 %). This is the dip "Valve overshoot" below asked of
`organwind.h`. The pipes read the pressure sample by sample, one block late (`PJ_WIND_SMOOTH`;
the old once-a-block read was inaudible). `PJ_WIND_FIX` holds every chest at a pressure, to measure;
`PJ_WIND_TRACE=file` writes each block's pressures, demands and the tremulant's rate.

**The key channels** (2026-12-04, `PJ_WIND_GROOVE`, `PJ_WIND_GROOVEPED`, `PJ_WIND_PALLETG`,
`PJ_WIND_FEET`, `PJ_WIND_BOXL`). Why the box dipped only 0.16-0.26 % for a hymn chord: it was
drawn by the pipes' steady flow alone, which rises with the pallet (24 ms) and the foot (6 ms),
slower than the box's quarter period (~13 ms at 19 Hz), so the conveyance kept up and the box saw
a ramp, not a step; the regulator was not the limit (its loop is at ~4 Hz, the dip is over by
then), nor lumping into four divisions as such. What was missing is the air the opening pallet
puts into its channel: a slider chest's channel (~20 x 70 mm, 1.2 m through the chest: ~2 L at
middle C, x2^(0.32 per octave) wider in the bass; the pedal's x4) stands at the room's pressure
while its pallet is shut, and fills to the box's through the pallet (an orifice, 108 L/s fully
open at middle C, the bass's and pedal's as their channels) within ~3 ms: 2 L of channel on
0.6 m³ of box is 0.33 % of the box's air. So now each key's channel on each chest has its own
state (`src/organwind.h` groove(): the pallet's first-order travel, the orifice's sqrt law solved
exactly per sample, the charge drawn from the box; shut, it empties through its drawn pipes,
~10-20 ms, a key struck again sooner takes less; an open, full channel joins the box's own air as
a compliance and costs nothing); the pipes' feet draw their own fill too (0.3 L per L/s of a
pipe's flow: ~0.15 L at middle C, ~0.9 L at 8' C), as their modelled foot pressure rises. The
box's air is now its own volume, 0.6 m³ (the 0.7 m³ held the channels, now apart; the old pair
19 Hz / 0.0016 had put 0.95 m³ in it), the conveyance's inertance as before: ~24 Hz.

| Plenum (`-seq`, keys together) | before: dip, at | after: dip, at; overshoot |
|---|---|---|
| one key (C4, Principal 8') | 0.02 %, 21 ms | 0.26 %, 3 ms; +0.06 % |
| hymn chord C3 G3 C4 E4 | 0.26 %, 23 ms | 1.14 %, 3 ms; recovered by 13 ms, +0.08 %, then the steady draw's 0.22 % at 45 ms |
| six keys | 0.32 % | 1.57 % |
| the pedal's C3 (its own box 2.5x) | 0.16 %, 78 ms | 0.35 %, 3 ms |
| tutti + hw-super + sw-sub, ten keys | HW 2.0 %, SW 2.9 % | HW 3.0 %, SW 4.5 % |
| a hymn by `-play` (the fonds coupled, keys spread by the touch) | 0.3-0.5 % a chord | 0.6-1.2 % |

The held sag is the same (the full chord's 14.7 -> 14.8 % at 4 s; a plenum chord's -0.12 %); the
tremulant 5.43 Hz, 9.5 -> 9.3 % p-p. The pipes' tuning in a held chord within 0.02 c (the pitch
log, 805 pipes recalibrated, none off by 5 c). A held note under another chord's attack: its
pitch's lowest reading the same within 0.02 c: a 1 % dip for ~10 ms would move it ~0.5 c for a few
periods (estimated from the droop), under the jet's own scatter. Cost: none measurable (the three-rank fuzz 6467 ns/sample,
was 6474; the wind's step 51 -> 56 ns with 40 channels open, ~5 ns a channel while it fills).
Not built: the channel's pressure as the pipes' foot (they still follow their pallet and foot
model on the box's pressure), the runnings between neighbouring channels.

**The droop** (`PJ_WIND_PITCH`, 0.6): the pipes alone go ~0.25 c flat a % of sag (the Principal,
Gedackt and Gamba at -8 %: -1.4 .. -3.0 c), half of the user's choice; with the rule ~0.54 c a %
(-3.0 .. -6.6 c). The rule stays. The reeds go +0.4 .. +1.6 c sharp by themselves.

**Octave couplers** on each manual's chest: `hw-sub`, `hw-super`, `sw-sub`, `sw-super`,
`pos-sub`, `pos-super` (in a registration, `PJ_ORGAN_ONLY` or `PJ_ORGAN_STOPS`). A key opens its
chest's key an octave below or above too, through the unison couplers as well; past C2 and C7 no
pipe sounds (a 61-note chest). The plan's grand choeur takes the swell's octaves aiguës at ff and
its graves too at fff (`PJ_ORGAN_OCTCOUPLERS`, 0: none); the Baroque plans never.

**The file's swell**: a planned organ's channel whose CC 11 moves (twice or more, over 16 steps)
opens and closes the swell boxes itself (0 closed, 127 open), over the plan's openings
(`PJ_ORGAN_FILESWELL`, 0: the plan's always). CC 7 is the fader, as for every instrument. The
sustain pedal, pitch bend, the mod wheel and aftertouch do nothing, on purpose: a pipe organ has
none of them.

**The Pedal on the bass line** (`-inst organ`, and `-play` with no pedal track): the lowest key below
the split takes the Pedal only when it goes down below the bass or within 80 ms of the bass's release
(`PJ_ORGAN_BASSLINE`, `PJ_ORGAN_BASSWIN`); a tenor's note left lowest does not. Its key takes the
pedal's 15 c tuning range (`PJ_ORGAN_PEDALON`).

**organ-88's splits** keep a line on its division within 4 semitones of a split
(`PJ_ORGAN_SPLITHYST`, `PJ_ORGAN_SPLITHOLD`; 0: fixed).

**The calibration** says what it could not do: `organ: calibration of N pipes: K off by more than
5 c (...), M not speaking (...)` (`PJ_CAL_WARN_C`; `PJ_CAL_SAY` always). Now: none on either organ, every pipe of both
within 1 c of its target. Until 2026-12-04 the large organ had 5 (the Contra Posaune 32''s
C2-B2, +5 .. +12 c).

**The bass reeds' resonators in double** (`PJ_ORGAN_REEDDBL_HZ`, 80 Hz: the reed pipes
below it; 0: all in float, as before). A reed's resonator modes are two-pole band-passes
at 96 kHz; at 16-60 Hz their poles lie within 1e-4 of the unit circle, and in float the
coefficient a1 = 2 r cos w ~ 2 - w^2 keeps w^2 to a few ulps. The lowest mode's frequency
could only move in steps of ~10 % at 16 Hz, ~3 % at 32 Hz, ~0.7 % at 65 Hz, so the
speaking pitch sat on plateaus and jumped when the calibration retuned it (the Contra
Posaune's C2: 15.97 Hz at two tunings 0.3 % apart, then 16.39). The calibration could not
land: the Contra Posaune 32' was left at +5 .. +12 c at C2-B2 and +2 .. +5 c up to A#3, and
the 16's basses (Posaune, Trompete, Fagott, Dulcian) at +2 .. +5 c. In a render the
Contra Posaune's C#2 sounded -12.7 c, F2 -9.7, C3 -4.5; the Posaune's and Trompete 16's
C2 -4.5. With the modes in double every reed pipe of both organs is within 1 c in the
calibration, and the renders within 0.5 c. The 16's timbre moves by under 1 dB up to the
16th harmonic (their resonators now where they were voiced); the Contra Posaune's upper
harmonics by a few dB. The double loop is not slower (fewer instructions than the float
one in a held pedal chord).

## Valve overshoot (trial, off by default)

`ReedPipe::setGroove`: the air slug through the pallet and toe (inertance) fills the
groove and foot (compliance), and the pipe bleeds them. The pallet's opening sets a
turbulent loss. The overshoot is therefore a response to the valve and is not imposed.
The drive is raised by the steady losses so that the settled pressure is the chest's.

Knobs: `PJ_POSAUNE_TOE` (toe resistance; below 0 is off), `PJ_POSAUNE_PALLET` (pallet
time multiplier), `PJ_POSAUNE_GROOVE_HZ` (45), `PJ_POSAUNE_TURB` (0.3),
`PJ_POSAUNE_BLEED` (0.25).

The organ's pedal pallets take about 34 ms (a first-order time constant), too slow
to overshoot at 45 Hz. Overshoot needs a snappier pallet:

| `_PALLET` | `_TOE` | Overshoot at a 34 ms pallet |
|---|---|---|
| 0.5 | 0.6 | 1.6 % |
| 0.4 | 0.45 | 4.9 % |
| 0.3 | 0.45 | 7.7 % |
| 0.25 | 0.3 | 12.7 % |
| 0.2 | 0.2 | 18.4 % |

Two earlier attempts were discarded: scaling the pressure during the valve's rise
never exceeded the chest pressure, and a prescribed underdamped step made every
note start far too fast.

Physics notes the user supplied (not independently checked): overshoot about 0 % for
closed-toe or slow keys, 10-25 % for open-toe tracker attacks, 25-40 % for very fast
valves, ringing at 20-100 Hz. The pallet box dips meanwhile. Jet speed follows the
square root of foot pressure, so an overshoot can excite upper partials before the
fundamental locks, which voicers shape into chiff. If adopted, flues should get this
too, and `organwind.h` should supply the pallet box's dip.

## Adaptive tuning and short notes

A key used to count as "young" for 150 ms and was re-solved freely at each neighbour's
arrival, by up to its whole range, so a pipe already speaking could bend audibly (BWV
549 near 4:55). Now a key takes its place in its first 40 ms, before it speaks, and
keeps it for its first `PJ_JI_SHORT_MS` (600). Only a key held longer moves, at most
3 cents a solve. Short notes are hard to place by pitch, but a bend in them is audible.

**`jyrki-heuristic` looks ahead in `-play`.** As a key lands, it is tuned against what the
score has sounding `PJ_JI_AHEAD_MS` (150) later. Keys about to be released no longer
pull it, and keys about to arrive do, as partners only. Live playing cannot look ahead.

**Later:** record each note's ideal tuning over its life and start it at that timed
average, so that it need not move at all.

## Ideas

- German Protestant churches tend to be drier and clearer (the user's note gives an
  occupied Thomaskirche at about 1.6 s), French ones longer and darker. A Janakkala
  room smaller than the current 50 x 18.3 x 21.5 m nave would suit its articulate voicing.
