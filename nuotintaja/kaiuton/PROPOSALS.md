# kaiuton: 100 proposals for taking the hall off a recording without taking the held notes with it (2026-12-11)

The owner asked for 100 proposals on removing the hall as well as possible without spoiling the sustained notes
in the music. They also asked for a system that measures or guesses how well each works, and for this to be
solved first as a separate part of nuotintaja, called kaiuton ("echoless"). The bench is in this folder; how it
measures is in the README.

The fault to avoid: the standard ways take the room's tail from the sound *as heard*. Under a held note,
what is heard is the note plus its own build-up, so the estimate takes the note again and again. In the
bench this is `specsub`, held notes −3.1 dB against the truth, the "strings removed". A held note in a
room is louder than the note alone by the room's steady share, and only that share should go.

## A. What the room is, read from the recording (1–15)

1. **Fastest falls per band.** The room's decay is the fastest a band ever falls over 0.4 s. A note can
   end more slowly than the room lets it, never faster. `room.py`.
2. **Falls only after the direct sound has gone.** Start the slope 30–60 ms after a fall begins, so the
   drop of the direct sound is not read as the room. The fastest falls otherwise read too short.
3. **The decay's two slopes.** Early (0–150 ms) and late slopes read apart. Halls fall faster at first
   (early decay time under RT60), and the early part is the one that blurs the notes.
4. **The steady share from the attacks.** At a sharp onset, the direct sound jumps at once while the
   room builds up over its RT. The ratio of the jump to the level 0.5 s later is the room's steady
   share (reverberant/direct) per band.
5. **The steady share as the largest the sound allows.** The tail predicted from the dry estimate may
   exceed what is heard on only 1 % of the power. This is the largest tail level that is never
   impossible (nuotintaja's `sd.py`, here `onepole k=None`).
6. **The room from the whole picture at once.** Fit wet power = dry power ⊛ a kernel per band, with
   the dry non-negative and sparse in time, and the kernel exponential with a free early part. This is
   blind deconvolution in the power domain (Kameoka's NMF dereverberation).
7. **The room from silent notes' neighbours.** Bands where no note can sound (between the harmonics of
   a single held tone) hold only the room. Their level against the harmonics' gives the steady share
   directly.
8. **The room from the end of the piece.** The final chord's free tail, when the excerpt has one, is the
   cleanest reading; check it against the readings from the middle.
9. **The bass's longer time.** Halls ring longer under 250 Hz. Instruments ring longer there too, so read
   the bass from staccato and pizzicato only, not from held notes.
10. **The air's highs.** Above 4 kHz the decay shortens with the air. Read the top from the short
    noise of bow changes and consonant-like attacks, which have no ringing tone.
11. **The room against a library of rooms.** Read the decays, then choose the nearest of pajupilli's
    rooms (and its RT60/RTHIGH knobs) by the fastest falls in every band. The room is then a known
    one, with its early reflections.
12. **The direct-to-reverberant ratio from the stereo.** The direct sound is correlated between the two
    microphones and the late field is not. The coherence per band over time gives the DRR per band.
13. **The room read twice and reconciled.** Readings from the falls (1) and from the steady share
    (4–5) both imply one decay. Where they disagree, an instrument's ring is being read as the room
    (a piano, timpani, pizzicato).
14. **The excerpt's own reading checked by the bench.** Run `room.py` on the test set's wet renders,
    whose rooms are known. The error of the reading is the error in every method that uses it, and a
    calibration factor can follow from it.
15. **The room's time-variance ignored on purpose.** A hall is time-invariant: one kernel for the whole
    piece. Any method that lets the room change from frame to frame lets it take notes.

## B. Keeping the held notes (16–35)

16. **Feed the tail model with the dry estimate, not with what is heard** (nuotintaja's proposal 176).
    R(t) = a R(t−1) + c D(t−1), D = W − R. A steady note gives D = W / (1 + k): the room's share taken
    once. `onepole`.
17. **Subtract only what decays.** A cell's power that has not fallen at the room's rate since the
    previous frame is not tail. The tail estimate is capped by the decayed level of the previous frame's
    total.
18. **A note held is louder than its tail.** In a steady stretch, the removal may take at most the
    room's steady share (k / (1 + k)), however much the model says.
19. **Partial tracking under the room.** Follow each partial of a held note (frequency, level). A track
    that keeps its frequency steady and its level up is direct sound, and its cells are kept
    (sustain-guard mask).
20. **The vibrato as the witness.** A violin's vibrato moves its partials 5–6 times a second. The room
    smears the vibrato into a wide band, while the direct sound is a narrow moving line. Keep the moving
    line and take the smear.
21. **The bow's noise as the witness.** Bow noise in a held note is direct sound with a fast, irregular
    envelope that the room smooths. Its presence marks the note as still played.
22. **Onsets plus a decay prior per instrument.** A held wind or bowed note does not fall by itself; a
    piano or plucked note falls at its own rate. Classify each partial's envelope by family, and remove
    from it only what is more than the family's own envelope.
23. **Held notes known from the score's first pass.** nuotintaja's notes say which keys are held and
    when they end. Before an end the room's share is only k; after it, all is room.
24. **The release is where the room is.** At a note's end the direct sound stops; everything after is
    tail. The removal should be strongest just after ends, and gentle inside notes.
25. **A gain floor that follows the note.** Instead of one floor (−25 dB), the floor in a cell rises with
    the evidence that a note is sounding there (19–21). Held cells cannot be cut more than 3 dB.
26. **Smoothness of the gain along the note.** The removal's gain on a held partial should change
    slowly. A flickering gain is musical noise, and it also lowers the note's level.
27. **Over-subtraction only after ends.** The tail estimate's scale grows only where the band is falling,
    not where it is steady or rising.
28. **The held notes as the measure of k.** In stretches the score holds, the steady share is
    W / D − 1. With D unknown, the tail after the note's end gives D's level times k at once.
29. **Two-sided recursion.** Run the one-pole inverse forward and also backward in time, with the
    backward pass using the attack-side model. Cells both passes keep are direct.
30. **The masking threshold as the limit.** Take the room only where it is above the music's own
    masking threshold. A tail under a loud held note is masked anyway, and taking it only hurts the
    note.
31. **Keep the early reflections with the note.** Reflections within 30 ms fuse with the direct sound and
    colour it slightly but do not blur. Take only the late part (delay ≥ 3 frames), and hold the
    note's level.
32. **The held note's level from its first 100 ms.** A note's level after the attack (before the room
    builds up) tells how loud it is. Hold the later level at that, unless the player swells (bow ride).
33. **A crescendo is not a room.** A rising held note has a tail behind it that is weaker than the note.
    The steady-state assumption overestimates the tail in a crescendo and underestimates it in a
    diminuendo; follow the slope.
34. **The tremolo and repeated notes.** Repeated eighths on one key (Mozart's violas) are short notes on
    one partial track. Between them the room fills, and that room is to be taken. Do not mistake the
    filled gap for a held note.
35. **Respect the bench's `sus` as a hard limit.** Choose every method's knobs on the test set with
    held-note loss under 1 dB, then minimise Zimtohrli. Two numbers, not one compromise.

## C. Linear inverse filtering (36–50)

36. **WPE with a longer delay.** Weighted prediction error predicts the late tail from frames ≥ delay
    ago. A held note predicts itself, so make the delay longer than a note's coherence (50–80 ms) and
    weight by a variance that excludes held partials.
37. **WPE on the dry estimate's variance.** The WPE weights come from the current power estimate. Take
    them from the one-pole dry estimate (16) instead, so that held partials are not treated as
    reverberant.
38. **Multichannel linear prediction with the stereo pair.** The two channels see different room
    responses and the same direct sound. Use the cross-channel prediction (MINT-like), which needs no
    model of the source.
39. **An inverse filter from a known room.** With the room chosen from the library (11), render the
    room's impulse response from pajupilli and invert it by least squares with regularisation, per
    band.
40. **Homomorphic (cepstral) lifter.** Reverberation adds a long smooth tail to the log spectrum's time
    course. Lifter the cepstrum per band over time, keeping the note's harmonic peaks.
41. **Phase-aware subtraction.** Instead of a power gain, subtract an estimate of the complex tail:
    linear prediction across frames per bin. Exact where the room is linear; the held note's phase
    keeps rotating steadily, which tells it apart.
42. **The tail predicted in the complex STFT from the dry estimate.** As 16, but complex: R(t) =
    Σ G(k) D̂(t−k) with G fitted per bin by least squares on falls only.
43. **Kalman filter on each bin.** State: the reverberant field per bin as an AR process; observation:
    W. The direct sound is the innovation. Its variance prior is low inside held notes and high at
    onsets.
44. **Long STFT for low frequencies, short for high.** The room's tail per bin is easier to model when
    the bin is narrow. Use a CQT-like resolution (the nuotintaja semitone grid) for the bass.
45. **Subband inverse filters at octave bands.** Polyphase subbands with critical sampling, and a short
    inverse filter in each, fitted on the falls.
46. **The early part inverted, the late part subtracted.** Invert the first 50 ms (a short, well-posed
    filter) and subtract the statistical late tail. The two errors are of different kinds and add
    less.
47. **A reverb-free pajupilli room as the target.** Learn the linear filter that maps pajupilli's wet
    renders to their direct sound on the test set, and use it on the recording (if the rooms are
    alike).
48. **Least-squares fit of a room in pajupilli's own form.** Fit the FDN's parameters (RT, RTHIGH,
    scatter, line lengths) to the recording's spectrogram given nuotintaja's notes, then subtract the
    rendered room part (`PJ_ROOM_OUT 2`). This is synthesis-based removal.
49. **Robust norms.** Fit the inverse filters with an L1 or Itakura–Saito loss so that the notes' peaks
    do not dominate.
50. **Regularisation by the bench.** Each inverse filter's regularisation (ridge) chosen on the test set
    by the two numbers (35).

## D. Note- and instrument-aware removal (51–65)

51. **Harmonic masks from the notes found.** Where nuotintaja has a note, the cells at its harmonics
    keep the direct estimate. Elsewhere the full room is taken. Iterate: notes → room → notes.
52. **pajupilli renders the notes dry and in the room.** The rendered room part predicts the tail of the
    real notes (its decay, its colour). Take a gain from the ratio, clipped to what the recording
    allows.
53. **Template NMF with a room kernel.** Spectral templates per instrument and key from pajupilli. The
    activations are convolved with the room kernel per band, and only the activations are kept (the
    dry).
54. **The sustain prior in NMF.** Activations of bowed and wind templates are smooth over a note
    (penalise changes), plucked ones decay. The room then cannot steal a held note's activation, which
    would have to drop and come back.
55. **Onsets from the recording, ends from the decay.** Each note's start is sharp in any room. Its end
    is where the band begins to fall at the room's rate (not slower). The cells between are direct.
56. **The instruments' own ring kept.** Piano, harp, timpani and pizzicato decay by themselves. Their
    decay is not room. Read each instrument's ring from pajupilli's dry stems and take only the
    difference.
57. **Each section's spread.** A string section's many players smear the onsets. Their spread is not
    room and should not be read as a slow attack plus a tail.
58. **The pitch grid as the separator.** At A = 459 the partials sit on a known grid. Cells off the grid
    are room or noise, cells on it can be either. Off-grid cells give the room's level, which the
    on-grid cells then lose.
59. **The score's rests.** Where the score (or the first transcription) has a rest for every
    instrument, the whole spectrum is room. This is the cleanest steady-share reading and a hard
    check of a method.
60. **Chords held across a change.** When one voice keeps its note while the others move (the held test
    piece's viola), the kept note must stay level. The tail of the old chord is in the cells next to
    it, so the removal must be narrowband there.
61. **A singer-like formant prior for winds.** A held oboe or horn note's spectral envelope stays put.
    The room's tail of a previous note has the previous note's envelope. Separate by envelope
    continuity.
62. **Joint estimation with nuotintaja's level fit.** The room's steady share per band enters the fit as
    a parameter next to the notes' levels (the README's "notes and room together"). kaiuton then gives
    the start value.
63. **Stems from the result, then the room.** Render the current transcription's stems in the room; fit
    gains per stem and band (`vfit.py`), and take the remainder as the unknown. The removal is then
    only of the parts the model explains.
64. **The conductor's view.** In a texture with a held chord under a melody (Mozart's winds under the
    violins), the held chord is intended to be steady. A steady level over the chord is a better prior
    than any blind model.
65. **Ornament and vibrato tails.** A trill's alternating partials leave tails in each other's gaps.
    Read the trill as one held event.

## E. Learned removal, trained on pajupilli (66–75)

66. **A small mask network trained on the test set's pairs.** Train it on wet → ideal ratio mask over
    many pieces and all pajupilli rooms (smallhall … church, RT60 knobs). Its input is the log
    spectrogram ± 1 s.
67. **The network gets the room's reading as input.** Feed it the fastest falls (1) per band, so it
    generalises to rooms between the training ones.
68. **The loss is the bench's.** Train on the log-spectral error plus a held-cell penalty (35). The
    network then cannot learn to cut sustain.
69. **Per-band gradient-boosted gains.** Features per cell: level, its slope over 50/100/300 ms, the
    one-pole dry estimate, the steady flag, the band's room reading. Target: the log ideal gain. Cheap
    and interpretable.
70. **A recurrent one-pole with learned constants.** The one-pole inverse (16) with a, c, floor and
    delay per band and per local state, learned by gradient through the recursion.
71. **Augmented rooms.** pajupilli's rooms with RT60 0.8–5 s, RTHIGH 2–5, scatter 0–0.9 and listener
    distances, so that the learned removal is not tied to one hall.
72. **Augmented music.** Every GM instrument, held and short notes, chords, tremolo, vibrato, from
    pajupilli's test pieces: the training holds sustained notes in plenty.
73. **A diffusion-style refiner.** After the mask, refine the dry estimate by a model trained to make
    pajupilli dry renders out of masked ones, which removes musical noise.
74. **Train against Zimtohrli directly.** pyohrli has no gradient, so use evolution strategies on the
    small model's few parameters (69–70).
75. **Distillation from the ideal mask.** The ideal ratio mask (`ideal.py`, zr 0.48 on the test set) is
    the teacher, and the student sees only the wet.

## F. The stereo pair and the space (76–83)

76. **Coherence-based late-field suppression.** The late field is diffuse, and its coherence between
    microphones 2 m apart is sinc(kd), near zero above 200 Hz. The gain per cell is the share of the
    power that is coherent.
77. **The direct sound's inter-channel delay.** Each instrument sits at a fixed stage position, so its
    direct sound has a fixed delay and level between the channels. Cells matching a known instrument's
    position are direct (DUET-like).
78. **Beamforming toward the stage.** Delay-and-sum toward each section's position; the room comes from
    every direction and averages down.
79. **Mid/side split.** The direct orchestra is mostly in the mid, while the room fills the side. The
    side's level gives the room's level per cell, an estimate free of the note model.
80. **Spatial covariance model.** Per bin, the observed 2×2 covariance = the direct steering × the
    direct power + the diffuse coherence × the room power. Solve for both powers per cell (a
    multichannel Wiener filter).
81. **The room's stereo build-up time.** The coherence falls as the room builds up after an onset. Its
    time course gives the room's onset rate independently of the falls.
82. **Mono as the fallback.** Old recordings may be mono; every stereo method needs its single-channel
    twin in the bench.
83. **Stereo pajupilli renders with moved microphones.** The test set's renders at other listener
    distances (`PJ_CONCERT_LISTENER`), so that the DRR varies as it does between recordings.

## G. Measuring and guessing success (84–100)

84. **Exact truth from one performance.** pajupilli renders the same performance twice, the whole room
    and only the direct paths (`PJ_ROOM_OUT`, new: the room still runs and the players still hear it).
    Their difference is exactly the room (−126 dB rounding). `corpus.py`.
85. **Zimtohrli to the truth, over doing nothing.** zr = Z(dry, out) / Z(dry, wet): 1 for untouched,
    0 perfect. The ideal ratio mask scores 0.48. `score.py`.
86. **The held notes' level against the truth** (`sus`). This reads the fault the owner heard, and it
    needs no listening.
87. **The room left where the truth is silent** (`tail`). This reads the removal itself, and it is blind
    to what happens to the notes.
88. **Both at once, as a frontier.** Plot `tail` against `sus` for every method and knob. The good
    methods push the frontier toward lower tail at no held-note loss, and a single score would hide
    the trade.
89. **Tuning and check sets.** Knobs are chosen on four pieces (Mozart's transcription, the sarabande,
    the held test, Beethoven's Adagio) and judged again on three others (Corelli's Grave, Haydn's
    Andantino, the flute and piano).
90. **A held-note test piece.** A string chord held 4 beats under staccato oboe, a horn swelling through,
    a chord change with the viola's note kept, a cut-off into silence. `held.mid`.
91. **Blind consistency on the recording.** Put the estimated room back on the output (the same model,
    forward) and compare with the recording. The removal must explain the recording, held notes
    included: a method that took the strings cannot put them back. `blind.py`.
92. **Blind decay check.** After a good removal, the fastest falls are the instruments', much faster
    than the room's. Read 1 on the output.
93. **Blind steadiness check.** Held notes in the recording (steady for 300 ms) must stay steady in the
    output, with the same level relative to their attack. The output's held cells against its attack
    cells, compared with the recording's.
94. **Guessing the truth from the blind readings.** On the test set, regress `zr` on the blind readings
    (91–93) across all methods and knobs. The fit, with its error, is then the guessed success on
    the real recording.
95. **nuotintaja's own end result as the final judge.** The removal is good if nuotintaja's
    transcription from the dry estimate renders closer (dry against dry) than from the recording
    (wet against wet). It is the judge of the whole chain.
96. **The decay match as a judge.** nuotintaja's renders in the room read from the recording against
    the recording. The room the removal assumed must give the right falls (nuotintaja's proposal 7).
97. **Listening pairs.** 10–20 s, the wet and the output, the interesting part at 2 s: the held chord,
    the cut-off. The owner's ear outranks every number.
98. **Per-band and per-family breakdown.** `zr`, `tail` and `sus` per octave and per piece, so a method
    that helps the winds and hurts the strings shows it.
99. **Noise and repeatability.** Every method is deterministic, so the bench has no noise across runs.
    Its uncertainty comes from the pieces: report the spread over pieces, not over takes.
100. **A rule for adopting.** A method is taken into nuotintaja when it lowers `zr` on both the tuning
     and the check set, keeps `sus` within −1 dB, and lowers nuotintaja's Zimtohrli (95) on the Mozart
     40 recording.
