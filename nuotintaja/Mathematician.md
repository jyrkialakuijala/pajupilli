# The mathematician's notes: how the sound could be divided

Notes of a mathematician who knows his linear algebra, asked (the owner, 2026-12-08) to consider
what is possible in dividing a recording into its notes, its instruments, its room and its recording
chain, and to speculate freely. 138 candidate algorithms follow, each with what it assumes and what
would break it. Nothing here is tried unless it says so; "tried" points at `README.md`.

## 0. The problem written down

- `x(t)`: the recording, one or two channels. `X(f,t)`: a complex time-frequency picture of it (an
  STFT, or the rotator bank's phasors). `V = |X|^2`: its power, an `F x T` matrix, non-negative.
- `W`: `F x N`, a column a note of an instrument (its spectrum: a template). `H`: `N x T`, a row a
  note's level in time (its activation). The dry music is about `W H`: a product of low rank with
  non-negative factors.
- The chain is linear: a kernel `k_f(tau)` per band, so `V(f,t) ~ sum_tau k_f(tau) (W H)(f,t - tau)
  + noise`. On the waveform it is exact: `x = h * s + n`; on powers it holds on average (the tail's
  phases are random), not sample by sample.
- So the model is **bilinear** in (`W`, `H`), **trilinear** with `k`. Every method below is a way to
  break that product: fix a factor and the rest is linear least squares; or lift the product to a
  matrix of rank one and it is linear again in a bigger space; or find a structure (sparsity,
  harmonicity, non-negativity, shift invariance, independence) that makes the factors unique.

Counting: a piano piece of 5 minutes at 10 ms has `T = 30000`; `N = 88`; `F` about 300. `V` holds
9 million numbers; `H` 2.6 million of which perhaps 1 % are not zero; `W` 26000; the kernel a few
thousand. The data outnumber the unknowns 300 to 1 once sparsity is counted. The difficulty is not
the count: it is **coherence**. The template of C4 lies almost inside the span of C3's (every partial
of C4 is a partial of C3), so the matrix `W` restricted to an octave pair, a twelfth, a double
octave is badly conditioned, and the answer there is decided by priors, not by the data. Every
algorithm must be asked: what does it do about the octave?

Ambiguities that no algorithm removes without a convention: scale between `W`, `H` and `k`; a time
shift between `k` and `H`; a common spectral factor between `W` and the chain's equalisation; two
instruments in unison with equal spectra (the matrix has two equal columns).

## A. Factoring the spectrogram

1. **NMF, Euclidean.** `min ||V - WH||_F^2`, `W, H >= 0`, multiplicative updates or alternating
   non-negative least squares. The baseline. Not unique in general; favours loud partials.
2. **NMF, Kullback-Leibler.** The same with the divergence that matches Poisson counts: fits
   magnitudes better across 60 dB. The usual choice for music.
3. **NMF, Itakura-Saito.** Scale invariant: a partial at -50 dB counts as one at 0 dB. Is the
   maximum likelihood for a sum of Gaussian components in power: the only one of the three whose
   statistics are those of sound. Non-convex even in one factor.
4. **Beta divergence, beta fitted.** One family holding 1 to 3 (beta 2, 1, 0); beta chosen by the
   score on rendered truth. A fractional beta near 0.5 is often best: worth the sweep.
5. **Harmonic NMF.** Each column of `W` constrained to a comb at `h f0 (1 + B h^2)^(1/2)` with free
   weights: `W = sum_h a_nh C_nh`, linear in `a`. Removes non-musical atoms; octave ghosts remain
   (tried in `joint.py`: 46 notes for 21).
6. **Source-filter NMF.** `a_nh = e(h f0_n) u_n(h)`: an instrument's resonance `e` over frequency,
   shared by its notes, times an excitation. Fewer unknowns (a smooth `e`), and a C4 cannot borrow
   C3's odd partials without paying in `e`. Log-linear: fit by alternating least squares in logs.
7. **NMF with templates from pajupilli, fixed.** `W` rendered, not learned: then `H` is one convex
   problem (non-negative least squares a frame). Exact if the recording's instrument is ours; else
   biased. The bias is measurable: the residual's spectrum.
8. **Templates adapted from pajupilli's.** `W = W0 D + E`: ours times a free equalisation `D`
   (diagonal) plus a small penalised correction `E`. The chain's equalisation and the instrument's
   difference are both absorbed: two diagonal scalings, of which only the product is identifiable.
9. **Several templates a note.** A note is not one spectrum: attack, sustain, soft, loud. `r`
   columns a note, activations tied in a group (see 22). A piano key needs about three.
10. **Convolutive NMF** (Smaragdis). An atom is a small spectrogram patch `W_n(f, tau)`, activations
    are impulses at onsets: `V ~ sum_n W_n *_t h_n`. A note's whole evolution is in the atom: `h`
    becomes truly sparse (one impulse a note), which is what the room kernel needs (README, next
    step 1). Costs: a fixed length an atom; long notes need a sustain mechanism.
11. **NMF deconvolution in both axes (NMF2D).** Shift in time and in log frequency: one atom an
    instrument, moved by pitch. On a log-frequency axis a transposition is a shift, so all the notes
    of an instrument are one atom convolved with a pitch-time impulse plane. Very few unknowns.
    Wrong in detail (formants do not shift with the pitch): pair with 6.
12. **Shift-invariant PLCA.** The probabilistic form of 11 (EM on a multinomial model), with priors
    easy to add (sparsity as an entropic prior, continuity).
13. **Separable NMF / successive projections.** If every note sounds alone somewhere (a "pure
    frame"), the columns of `W` are among the columns of `V`: found exactly, in polynomial time, by
    picking the extreme rays of the cone (SPA, XRAY, vertex component analysis). A monophonic bar
    anywhere in the piece gives that instrument's templates for free. Classical music has many.
14. **Minimum-volume NMF.** Without pure frames: among the factorings, the one whose `W` spans the
    smallest simplex. Unique under a "sufficiently scattered" condition far weaker than
    separability. The right uniqueness theory for chords-only textures.
15. **Convex NMF / archetypal analysis.** `W = V A`: templates as convex combinations of heard
    frames. Keeps atoms on the data; robust to the model's own errors.
16. **Semi-NMF on complex or signed data.** `H >= 0`, `W` free: for pictures that are not
    non-negative (a mid/side difference, a real part).
17. **Complex NMF** (Kameoka). `X = sum_n W_n H_n e^{i phi_n(f,t)}`: additivity is exact in the
    complex picture, where powers only add on average. Needs a phase for every atom and bin: many
    unknowns, but phase continuity of a partial (`phi` advancing `2 pi f dt`) cuts them to one a
    partial a note.
18. **High-resolution NMF** (Badeau). Each band an autoregressive process whose poles belong to the
    atom: a partial is a damped rotating phasor, not a bin's power. Joins A to C below.
19. **Non-negative tensor factoring, stereo.** `V(c,f,t) ~ sum_n g_cn W_fn H_nt`: a three-way array
    of rank `N`. **Kruskal's theorem**: a three-way factoring is unique (up to scale and order)
    when `k_g + k_W + k_H >= 2N + 2`; with two channels `k_g <= 2`, so uniqueness is not given by
    the theorem for many notes, but pan gains group notes by instrument: the gain vector `g` is one
    per instrument, not per note. Rank in the channel mode = the number of stage positions.
20. **Block-term decomposition.** The right tensor model for 19: each instrument a block
    `g_i x (W_i H_i)` of low multilinear rank `(1, L, L)`. Unique under milder conditions than
    PARAFAC when the blocks' matrices are full rank.
21. **Coupled factoring with a score prior.** `H` factored again as `H ~ P R`: a pattern
    dictionary (chords, figures) times a rhythm. Two layers of low rank; classical accompaniment
    figures repeat. Speculative: deep NMF.

## B. Sparse recovery against a dictionary

With `W` given (rendered by pajupilli), a frame `v = W h + e`, `h >= 0` and sparse: at most ten
fingers, at most the ensemble's players.

22. **Non-negative least squares.** Lawson-Hanson active set. Non-negativity alone gives sparsity
    when `W`'s columns are in a pointed cone and the truth is sparse enough (Donoho-Tanner,
    Slawski-Hein): no penalty to tune. The clean baseline.
23. **Lasso, non-negative.** `+ lambda 1'h`. Recovery guaranteed when the mutual coherence
    `mu(W) < 1/(2k - 1)`; for octave pairs `mu` is near 0.7 to 0.9, so the guarantee fails exactly
    where music lives. Still useful with 26 and 27.
24. **Group lasso over a note's states.** The several templates of a note (9) as a group: the note
    is on or off as a whole.
25. **Sparse-group lasso over an instrument.** Two levels: is the instrument playing; which notes.
26. **Reweighted l1 / log penalty.** Closer to counting notes than the l1 norm is; each pass a
    weighted lasso. Breaks ties between a note and its octave in favour of one of them, not both.
27. **Octave-aware penalty.** A quadratic form `h' Q h` whose off-diagonal entries tax a note
    together with its octave, twelfth, double octave when the upper one adds no energy the lower
    cannot explain. A real chord with a doubled octave has the upper note's *own* odd-relative
    partials stronger than the lower's template predicts: the data decide, the penalty only
    refuses the free ghost. Speculative, cheap.
28. **Exact l0 for a frame by branch and bound.** At most 10 of 88: the tree is pruned by the
    NNLS relaxation's residual. Small enough to be exact for a piano frame; exact answers show
    what the relaxations lose.
29. **Orthogonal matching pursuit with harmonic atoms.** Pick the note most correlated with the
    residual, project it out, repeat. The first pick prefers the lowest note of an octave pair
    (it explains more): then the residual shows whether the upper note has energy of its own.
    That order is the right one.
30. **Matching pursuit on the waveform with rendered notes.** Atoms are pajupilli's notes as
    sound, shifted in time, scaled; the inner product needs the phase to match, which a physical
    model will not give for free: use the complex picture with a free phase a partial (17).
31. **CLEAN** (radio astronomy). The same greed with a gain below one and the dictionary's own
    sidelobes (here: a note's harmonics) subtracted with it. Known to converge for point sources:
    notes are the points, the harmonic comb is the "dirty beam".
32. **Sparse Bayesian learning.** A variance a coefficient, most driven to zero by evidence
    maximisation (automatic relevance determination). No lambda; gives each note a posterior
    variance: the confidence the README asks for.
33. **Joint sparsity over the frames of a note (multiple measurement vectors).** The same support
    for consecutive frames: row-sparse `H`, penalty `sum_n ||H_n,.||_2`. Recovers supports that
    single frames cannot: with `L` frames of rank `r`, up to `(spark + r - 1)/2` notes.
34. **Subspace pursuit on the frames' span (MUSIC for supports).** The span of a block of frames
    has dimension = the notes sounding; a note is on if its template lies in that span. A
    projection, no optimisation. Needs the notes' activations to differ in time (they do: decay).
35. **Fused lasso / total variation along time.** `+ lambda sum |h_t - h_{t-1}|`: activations
    piecewise smooth, notes with edges. Solved exactly a row by dynamic programming (taut string).
36. **Atomic norm, off the grid.** Partials as a continuous dictionary of sinusoids: a
    semidefinite programme (Toeplitz lifting) finds frequencies without a grid, to a resolution
    of about `1.26 / n` cycles a sample for `n` samples. For tuning and inharmonicity, not for
    whole pieces (cost).
37. **Harmonic atomic norm.** Atoms are combs, parametrised by `f0` and `B`: fewer atoms, each
    with its partials bound. No clean semidefinite form known to me: grid in `f0`, refine by
    Newton (38).
38. **Variable projection** (Golub-Pereyra). `min over f0, B, a` of `||x - A(f0,B) a||`: the
    amplitudes `a` are linear and are eliminated (`a = A^+ x`), leaving a search over two
    numbers a note. Gauss-Newton with the Kaufman approximation. The exact fit of a note's
    partials, for refining after the support is known.
39. **K-SVD / dictionary learning, non-negative.** Learn `W` under exact sparsity. Between 1 and
    22: sparser than NMF, freer than fixed templates.
40. **Slope / ordered l1.** Penalises large coefficients more: controls the false discovery rate
    of notes at a chosen level. A principled threshold in place of the swept one in `joint.py`.
41. **Simplex-projected gradient with a cardinality cap.** Projection onto `{h >= 0, ||h||_0 <=
    k}` is exact (keep the `k` largest): iterative hard thresholding. Converges under a
    restricted isometry that octaves violate; use after 27 or inside a note group.

## C. Partials as parameters: subspace and line-spectrum methods

A partial is `a e^{(-d + i w) t}`: a sum of `p` of them obeys a linear recurrence of order `p`, and
the signal's Hankel matrix has rank `p`. Fourier's limit (resolution `1/T`) does not bind here.

42. **Prony.** Solve the recurrence by least squares, root the polynomial. Exact without noise,
    poor with it.
43. **Matrix pencil.** The generalised eigenvalues of two shifted Hankel blocks are the poles
    `e^{-d + i w}`. Near the Cramér-Rao bound at moderate noise.
44. **ESPRIT.** The same from the signal subspace's shift invariance: `U_up Phi = U_down`. The
    best general estimator of partial frequencies and decays; gives each partial's damping, which
    separates an instrument's decay from the room's (two poles close in frequency, different in
    damping: the partial and its reverberant image are distinct poles only at the room's modes;
    in the diffuse field they are not, see E).
45. **MUSIC.** Noise-subspace pseudo-spectrum: `1 / ||E_n' a(w)||^2`. Peaks where a sinusoid is
    orthogonal to the noise space.
46. **Harmonic MUSIC.** `a(w)` replaced by the comb's whole subspace: one search over `f0`, peaks
    at pitches. The octave question becomes: does the comb at `2 f0` leave signal-subspace energy
    unexplained that the comb at `f0` explains. A statistical test, not a prior.
47. **Root-MUSIC / unitary ESPRIT in sub-bands.** 44 and 45 in each rotator band on the
    decimated phasor: tiny matrices (order 4 to 8), 300 bands in parallel. A band holds one to
    three partials. Probably the practical form.
48. **Cadzow denoising / Hankel SVD.** Project the band's Hankel matrix onto rank `p`, then back
    onto Hankel structure, alternately. Cleans partials before any other method; the low-rank
    plus structure projection is a clean instance of alternating projections.
49. **Structured low rank by nuclear norm.** The convex version of 48: minimise the Hankel
    matrix's nuclear norm subject to fitting the samples; fills gaps (clicks, dropouts) at once.
50. **Subspace tracking** (PAST, FAPI). The signal subspace updated a sample at a time:
    partials followed through vibrato and portamento, where block methods smear.
51. **Capon / MVDR filterbank.** A data-adaptive filter a frequency that passes it and minimises
    everything else: `1/(a' R^-1 a)`. Narrower than Fourier's main lobe, robust.
52. **Iterative adaptive approach (IAA), SPICE.** Sparse spectra without a tuning parameter,
    from weighted least squares with the covariance re-estimated. Good on short windows: fast
    low notes.
53. **Inharmonicity as an eigen-problem.** With the partials found, `f_h^2 = f0^2 h^2 (1 + B
    h^2)`: linear in (`f0^2`, `f0^2 B`) given the assignment of `h`. The assignment is a small
    integer problem (which `h` is each peak); solve by RANSAC over pairs of peaks. Gives the
    piano's string, hence which piano.
54. **Reassignment and synchrosqueezing.** The phase's time and frequency derivatives move each
    bin's energy to its true place: the rotator bank's phasors give instantaneous frequency
    directly. Not linear algebra, but it makes `V` sparser before any factoring.
55. **Polynomial phase by local linear regression.** A partial's unwrapped phase fitted by a
    quadratic over 30 ms: frequency and its slope with their covariance. The Cramér-Rao bound
    for frequency falls as `T^-3`: a 30 ms window at 40 dB gives a cent. Pitch is not the
    bottleneck: assignment is.

## D. Independence and stereo

Modern recordings have two channels. Two equations a time-frequency point.

56. **Mid/side and the pan histogram.** `log |X_L/X_R|` and the phase difference a bin: bins of
    one instrument cluster. A histogram, then masks (DUET). Assumes one source dominant a bin
    (W-disjoint orthogonality): true for most bins of a quartet, false in a tutti.
57. **Null steering.** With two channels a linear combination `X_L - g X_R` cancels one stage
    position exactly (for the direct sound). Cancel each instrument in turn and transcribe the
    rest: `N - 1` simpler problems, and what vanished is the cancelled part. The gain `g` is a
    function of frequency: a relative transfer function, estimated where that instrument plays
    alone (13).
58. **Relative transfer functions by the cross relation.** For one source, `x_L * h_R = x_R *
    h_L`: the stacked filter `[h_R; -h_L]` is the null vector of a data matrix. Smallest singular
    vector. Exact for one source without noise; identifies the room's two responses up to a
    common factor, blind.
59. **Independent component analysis** (FastICA, JADE). Two channels separate two sources. An
    orchestra is not two sources; a duo (voice and piano, violin and piano) is. Frequency-domain
    ICA a bin has the permutation problem.
60. **Independent vector analysis.** ICA with the bins of a source tied together: no
    permutation problem.
61. **ILRMA.** IVA whose source model is an NMF: the demixing matrix a bin and the low-rank
    spectrogram a source, by alternating closed-form updates (iterative projection). The best
    blind determined method known to me; for duos.
62. **Full-rank spatial covariance** (Duong, Vincent, Gribonval). Each source a 2x2 covariance
    a bin, not a rank-one steering vector: the room's diffuseness is inside the model. EM. Works
    under-determined (more instruments than channels) with a spectral model (NMF) a source.
63. **Multichannel NMF** (Ozerov-Févotte, Sawada). 62 and 19 joined: `V` a field of 2x2
    Hermitian matrices, factored as `sum_n G_n(f) W_fn H_nt`. The complete linear-algebraic
    model of a stereo recording of several instruments in a room.
64. **Joint diagonalisation of covariances over time** (SOBI, AJD). Sources with different
    spectra or envelopes: the covariance matrices at many lags or times share one diagonalising
    matrix. Needs only second-order statistics. A Jacobi sweep.
65. **Coherence weighting.** The inter-channel coherence a bin is near 1 for direct sound, low
    for the diffuse tail (spaced microphones decorrelate the reverberant field above `c/2d`).
    A Wiener gain from coherence removes the tail in stereo without a model of the notes. Cheap;
    try first on modern recordings.
66. **Direction as a third tensor mode with delay.** For a spaced pair the phase difference is
    `w d sin(theta)/c`: a linear phase over frequency, one slope an instrument. A robust line
    fit a note (its partials' phase differences against frequency) gives each *note* a position:
    which instrument played it. The assignment of notes to parts, from geometry.

## E. The room and the chain as linear systems

67. **Convolutive transfer function in bands.** In an STFT the room is, a band, a short complex
    FIR filter over frames (with cross-band terms that vanish for long windows). The honest
    linear model; its power version is the kernel `k_f` of section 0.
68. **Weighted prediction error.** Predict a band's frame from frames at least `D` back, subtract.
    Tried (`wpe.py`): worse than untouched on music, a held note predicts itself.
69. **WPE with a tonal exemption.** The prediction filter constrained orthogonal to the notes'
    own continuation: predict from past frames *after projecting out* the span of the templates
    active now. A constrained least squares (null-space projection); the held note is no longer
    visible to the predictor, only what is not explained by a current note. Needs a first
    estimate of the notes: alternate with B. Speculative, and the direct repair of what failed.
70. **Free decays stacked.** After a note stops, the band's power is the kernel's tail times one
    number. Stack all such segments as rows of a matrix: it has rank one, its first right
    singular vector is the tail's shape, with no exponential assumed. The instrument's own
    ringing (a piano's undamped strings) gives rank two or three: the vectors common to *all*
    instruments and keys are the room. The whole piece's offsets vote. Speculative, cheap,
    and what the owner's hint (the whole spectrogram first) points at.
71. **Onsets stacked.** The same at note starts: the first frames hold the direct sound alone
    (precedence), then the reflections arrive. The ratio of the build-up to the first frame,
    over all onsets in a band, is the cumulated kernel. Rank one again.
72. **One-pole inverse.** If the tail is exponential, the kernel `1 + a z^-1/(1 - lambda z^-1)`
    has an exact recursive inverse in powers. Tried (`sd.py`): modest gain in the STFT, a loss in
    narrow channels.
73. **Kernel as low rank over bands.** The matrix `K(f, tau)` is smooth in `f`: rank 2 or 3
    (a level curve and a decay curve). Fit `K = sum_r u_r(f) v_r(tau)'`: a few hundred numbers
    instead of thousands; the fit in `joint.py` would be better conditioned.
74. **Common acoustical poles.** All source positions in a room share the room's poles (its
    modes): the responses differ in zeros only. An autoregressive part common to every
    instrument, estimated from all of them together, a moving-average part each. Below the
    Schroeder frequency (about `2000 sqrt(RT60/V)` Hz: 54 Hz in the hall) modes are separate and
    this is exact; above, statistical.
75. **Blind deconvolution lifted.** `y = h * s` with `h = B a`, `s = C b` in known subspaces:
    `y` is linear in the rank-one matrix `a b'`. Minimise the nuclear norm subject to the linear
    equations (Ahmed, Recht, Romberg): convex, with recovery when the subspaces are incoherent
    and `dim a + dim b` is below the samples by a log factor. Here: `C` = the span of rendered
    notes (music is in a known subspace), `B` = short or exponentially windowed responses. The
    theorem says the problem is *possible*; the sizes are large (the lifted matrix is `K x
    N T`): use the non-convex form (alternating, with a spectral initialisation).
76. **Bilinear alternating least squares with spectral initialisation.** The practical 75:
    initialise from the top singular vectors of the back-projected data, then alternate the two
    linear solves. Converges locally at a linear rate under the same incoherence.
77. **Linear dynamical system a band.** State = the reverberant energy (or a few poles of it);
    input = the dry notes; output = the heard band. Kalman filter and Rauch-Tung-Striebel
    smoother give the dry input's posterior; EM gives the system. The one-pole of 72 is its
    smallest case, done properly: with noise, without clipping at zero.
78. **Subspace identification** (N4SID, MOESP). The room's state space from input-output
    data by an SVD of a block Hankel matrix of the data, order read from the singular values.
    Needs the input: use the current estimate of the dry notes; alternate.
79. **Sparse early reflections, diffuse tail.** The first 80 ms as a sparse impulse train
    (a few image sources: l1 deconvolution), the rest exponential noise. Two models joined at
    the mixing time.
80. **Cepstral separation.** A convolution is a sum in the log spectrum; the room's
    long response is at high quefrency, the notes' harmonic comb at `1/f0`. Liftering separates
    them where the comb and the room do not overlap in quefrency: low notes overlap. Mostly a
    diagnostic.
81. **Equalisation by matrix balancing.** `V ~ D (W H)` with `D` an unknown diagonal (the disc's,
    the microphone's response): if the long-term average spectrum of dry music of this kind is
    known from pajupilli's renders, `D` is the ratio; without, `D` and `W`'s spectral envelope
    are one product (ambiguity of section 0) and only a smoothness prior on `D` splits them.
    The alternating row-scaling is Sinkhorn's iteration.
82. **Wiener deconvolution when the chain is fitted.** Once `k` and the noise are estimated the
    best linear dry estimate is `K* / (|K|^2 + N/S)`: use it only to *look* at the dry
    spectrogram; the notes should be fitted through the forward model, not to a deconvolved
    picture (dividing by small numbers).
83. **Total least squares.** Errors in the dictionary as well as in the data: `(W + dW) h = v +
    dv`, the smallest singular vector of `[W v]`. The honest solve when our templates are
    approximately the recording's instrument.

## F. Old discs

84. **Speed as a shift on the log-frequency axis.** A wrong turntable speed moves every partial
    by the same number of cents: correlate the long-term log spectrum's fine structure with a
    semitone comb (tried in `sd.py` for tuning); the residue is the speed error modulo a
    semitone. The semitone itself (is it in D at 415 or in C sharp at 440) is section J's.
85. **Wow as the common mode of all partials.** Track many partials' frequencies in cents: a
    matrix partials x time. Vibrato belongs to a note; wow is common to all: after removing each
    row's mean the **first singular vector** in time is the wow curve (with a once-a-revolution
    period, 0.77 s at 78 rpm: a second witness). Resample by it. The same matrix's residual holds
    each note's own vibrato, clean.
86. **Side joins.** A jump of the common mode of 85 and of the noise floor's spectrum at the
    same instant: a change point. Tuning and equalisation estimated a side.
87. **Crackle as a sparse matrix.** `V = L + S + N`: low rank (music) plus sparse (clicks,
    broadband in frequency, one frame in time: a column-sparse `S`). Robust PCA with a
    column-sparse penalty (outlier pursuit): convex.
88. **Clicks by autoregressive interpolation** (Godsill, Rayner). On the waveform: an AR model
    predicts across the click; the missing samples are a linear least-squares solve with the AR
    matrix. The classical restoration; do before analysis.
89. **Surface noise by minimum statistics, then a noise atom.** The noise's spectrum from the
    quietest frames a band; then one fixed column in `W` with a free, slowly varying activation.
    Better than subtracting: the fit shares the energy by likelihood (IS divergence, 3).
90. **Missing rows.** Under 100 Hz and over 6 kHz nothing is recorded: delete those rows of `W`
    and `V`. The model stays linear. Bass notes are then known by partials 2 to 8 alone: the
    comb's spacing gives `f0` (the missing fundamental). The conditioning against the octave
    above gets worse, since the lower note's odd partials are fewer in the band: the test of 46
    says how sure.
91. **Disc distortion as second-order atoms.** A mild memoryless nonlinearity adds sum and
    difference tones of the strong partials. Linear in the lifted variable (products of pairs of
    activations): add atoms at `f_i +- f_j` with coefficients tied to `h_i h_j`. Only if the
    residual shows them.
92. **Hum.** 50 or 60 Hz and its harmonics, constant: a fixed rank-one term; project it out.

## G. Time: notes as events

93. **Events with envelopes.** `H_n = sum_j a_nj g_n(t - t_nj; d_nj)`: impulses at onsets
    convolved with an envelope family (attack, sustain of length `d`, release). The unknowns are
    a handful a note, not a number a frame. The fit is a sparse spike problem (convolutional
    sparse coding) in `t`, with `d` by search. This is the README's next step 1.
94. **Change points a pitch by dynamic programming.** Each row of the fitted note-likelihood
    segmented into off / attack / on / release with costs: exact by Viterbi (or PELT, linear
    time). Minimum durations enter as state durations.
95. **Semi-Markov model over notes.** As 94 with explicit duration distributions taken from
    the era's scores (a duration prior in beats once the tempo is known).
96. **Factorial HMM over the 88 keys.** Each key its own chain, the observation the sum. Exact
    inference is exponential; structured mean field, or the max-product relaxation, or exact a
    frame by 28 and chains only along time.
97. **Non-negative dynamical system.** `h_t ~ A h_{t-1}` with a learned non-negative transition
    (which notes follow which) and a gamma innovation: NMF with memory. `A` is the score
    prior's first-order shadow.
98. **Vibrato and pitch drift by the Jacobian.** `w(f0 + df) ~ w(f0) + df dw/df0`: a second
    column a note (the template's derivative in pitch), its coefficient over the first's is the
    pitch offset. Linear. Keeps a singer's or violin's note one note instead of two neighbours
    flickering; gives the vibrato curve for free.
99. **Portamento as a path.** Fine pitch states a cent grid, Viterbi with a smoothness cost:
    a slide is one path, written later as a slur or glissando, not as a chromatic run.
100. **Optimal transport as the fit's cost.** Compare `v` and `W h` by the cost of moving
     energy along the frequency axis (optimal spectral transportation, Flamary et al.): a
     partial 10 cents off costs little instead of everything. Harmonic templates become single
     Diracs at `f0` with a cost that sends harmonics home free: `W` is the identity, the
     problem a small linear programme a frame. Robust to tuning, inharmonicity, timbre
     mismatch between our instruments and the recording's. A serious candidate.
101. **Onset detection as a matched filter.** The whitened spectral flux correlated with the
     onset atom of 10: the optimal linear detector under Gaussian noise. Onsets first, then
     pitches at onsets only: far fewer frames to explain.
102. **Beat and bar as a lattice.** Onset times `t_j ~ b(q_j)` with `q_j` rational positions:
     for a fixed tempo curve a closest-vector problem in a lattice; the tempo curve by DP
     (`src/beatgrid.h`). The integer least squares is solvable by LLL reduction for short
     windows: exact rhythm for a bar given its two barlines.

## H. Analysis by synthesis with pajupilli

103. **Superposition of rendered notes.** The room and the chain are linear and the instruments
     nearly independent: the recording is `sum` of each note's render through the chain. With
     candidates rendered, the amplitudes are a linear least-squares solve in the complex
     picture, and the residual is orthogonal to every rendered note. What is left *is* the list
     of mistakes.
104. **Peeling.** Explain the surest notes (the loudest, the lowest of each onset), subtract
     their renders, analyse the remainder; repeat. Successive interference cancellation: each
     pass sees a better-conditioned problem.
105. **Gauss-Newton on the performance.** Parameters `theta` (each note's start, length,
     level; the instrument's few voicing numbers; the chain): `min ||V - R(theta)||`. The
     Jacobian by finite differences of re-rendered bars, block-sparse (a note touches only its
     own time span and partials): the normal equations are banded. Levenberg-Marquardt.
106. **An instrument's subspace.** Render one key over dynamics, articulations, pedal: the
     spectrogram patches span a subspace of dimension 3 to 6 (SVD). A note of the recording is
     then "which key's subspace holds this patch": projection residuals. The **principal
     angles** between two keys' subspaces measure how confusable they are: computed once for
     the whole keyboard, they are a map of what is possible (the octave, the twelfth) before any
     recording is opened.
107. **Fitting the instrument, not only the notes.** The recording's piano is not ours: a
     low-dimensional correction (an equalisation, a decay scale a register, inharmonicity `B`
     a key from 53) fitted on the surest notes, then held. Otherwise note errors are invented to
     explain timbre.
108. **Reversible-jump sampling over note sets.** Births, deaths, splits, merges, octave moves
     of notes, accepted by the likelihood of 103 and a score prior. Slow; gives posterior
     probabilities for the doubtful notes only (run it on the 5 % of bars that 103 flags).
109. **Beam search over chords.** At each onset the `k` best note sets by the linear fit, a
     transition score from a model of scores; the best path. Exact frames (28) inside.
110. **ADMM between sound and score.** `min f(notes; audio) + g(score)` with a consensus
     constraint: one step fits the sound, one step projects on what can be written (a grid, a
     voice count, a key). The two layers of the README correct each other instead of running in
     series.

## I. Learning, seen as linear algebra

111. **Unrolled iterations.** The updates of 2 or 23 written as layers with their matrices
     learned (deep unfolding, LISTA): a network that is initialised as a known algorithm and
     can only get better on rendered truth. Keeps the interpretability of `H`.
112. **A learned prior inside a linear solve (plug and play).** In 110 the score-side step is a
     learned denoiser of piano rolls; the audio side stays the exact linear model. The network
     never sees audio: it cannot be fooled by a recording chain it was not trained on.
113. **Discriminative templates.** `H = G V` with `G` learned so that `G W ~ I` under noise and
     the chain's variation: a linear classifier a note (a generalised inverse tuned for
     robustness, not for fit). The octave rows of `G` come out with negative lobes at the
     lower note's odd partials: the linear form of 46's test.
114. **Low-rank adaptation of templates to a recording.** `W = W0 + U S V'` with rank 2 or 3
     learned on this recording: the instrument's difference from ours, few numbers.

## J. What is possible: bounds and tests to compute before building

115. **The conditioning map.** For every chord type and register: the smallest singular value
     of `W` restricted to the chord plus its octave ghosts, in the noise's metric. Where it is
     under the noise, the notes are undecidable from the sound and the score prior must say.
     One afternoon with pajupilli's renders: tells where to spend the effort.
116. **Cramér-Rao bounds for two partials.** Two partials `df` apart observed for `T` are
     separable when `df T` is over about `1/ (SNR)^(1/2)` of the Fourier limit for parametric
     methods: at 40 dB, a tenth of `1/T`. A semitone at A0 (1.6 Hz) needs 60 ms, not 600: fast
     low notes are *possible* with C, impossible with a spectrogram.
117. **Unisons and doublings.** Two instruments on one pitch: the matrix has two columns
     differing only in spectral envelope and envelope in time. Identifiable when the templates'
     angle exceeds the noise; violin I and II in unison never; flute and oboe usually. In stereo
     the position decides (66). The count of players in a section is not recoverable; the
     orchestration must be assumed.
118. **The semitone of an old disc.** Speed and key are confounded exactly (84). What breaks
     the tie: open strings (a violin's G3 is its lowest: a note below it refutes a key), the
     piano's lowest A, a singer's formants (they do not move with the pitch when the *disc* is
     slow they do: formants shifted against the voice type's known places measure the speed
     independently of the key), the hum of 92 (mains frequency recorded on the disc moves with
     the speed: 50 Hz heard at 48.5 gives the speed outright). Three independent witnesses: the
     tie is breakable on most discs.

## K. The notable tones first

The owner, 2026-12-08: "it might be possible to detect the most special and notable tones first:
timpani, symphonic cymbal-crash, tubular bells, harp, pizzicato strings, piano, oboe, clarinet,
bassoon". This is the order for peeling (104): take first what cannot be mistaken, subtract it,
and the blended remainder (bowed strings, horns, flutes, trombones) is a smaller problem.

Measured on pajupilli's own dry renders (`trials/notable/`: one note of 17 instruments on 2 or 3
keys, velocity 90; the first 1.2 s as a quarter-semitone magnitude picture). Likeness: the cosine
with the most alike *other* instrument on the same key, 0 nothing in common, 1 the same picture.

| instrument | likeness | nearest | level at 0.6-1.0 s against 0.05-0.45 s |
|---|---|---|---|
| cymbal crash | 0.24 | (any note of any) | -11.9 dB |
| tubular bells | 0.38 | trumpet | -1.6 dB |
| timpani | 0.43 | pizzicato | -20.2 dB |
| clarinet | 0.62 | horn | -1.5 dB |
| bassoon | 0.64 | trombone | -0.3 dB |
| pizzicato strings | 0.67 | harp | -21.2 dB |
| oboe | 0.68 | trumpet | -0.3 dB |
| cello | 0.79 | trombone | 0.1 dB |
| string section | 0.80 | trombone | 0.1 dB |
| viola | 0.80 | horn | 1.9 dB |
| piano | 0.82 | harp | -9.1 dB |
| harp | 0.84 | piano | -7.7 dB |
| violin | 0.84 | flute | 0.5 dB |
| trumpet | 0.88 | trombone | -1.1 dB |
| horn | 0.89 | trombone | -0.5 dB |
| flute | 0.90 | horn | -0.2 dB |
| trombone | 0.91 | trumpet | -1.5 dB |

The seven least alike are all on the owner's list. The piano and the harp are alike only to each
other: as a pair (a struck or plucked string, falling freely) they stand apart from everything
sustained, and which of the two it is comes after. A crude measure (one loudness, dry, few keys,
no account of the attack's fine time): the order, not the numbers.

Why each is notable, and the detector that follows from it:

119. **Cymbal crash.** No pitch: thousands of modes, a noise-like plate. Energy over 5 kHz at
     -1.4 dB of its total, where the others have -15 to -95 dB. Detector: a broadband onset in
     the top bands followed by a smooth fall; one atom (a spectral envelope and a decay a band,
     rank one or two), not a comb. Taken first because it covers everything and nothing else
     explains it; under it the notes are read at lower confidence.
120. **Tubular bells.** A tube's bending modes: partials near (2n+1)^2, of which modes 4, 5, 6
     stand as 2 : 3 : 4 over a strike tone that is not sounded. High Q, each partial one pole
     that only falls. Detector: ESPRIT in the bands (47) finds long-lived poles; a set in those
     ratios is a bell. No harmonic comb fits it: the comb's residual is the witness.
121. **Timpani.** The membrane's (1,1), (2,1), (3,1), (4,1) modes near 1 : 1.5 : 2 : 2.5, low,
     struck, gone by a second (-20 dB), nothing over 5 kHz. Detector: a low onset whose poles
     stand in those ratios; the pitch is the first's, the "fundamental" an octave under is not
     there. A wheel-turned glissando is the head's tension: all four move together.
122. **Pizzicato strings.** Harmonic, one impulse, a fast fall (-21 dB at 0.6 s: the finger's
     flesh damps it), no bow noise. Detector: an onset, a harmonic comb, poles with short
     decays rising with the partial number. Against the harp: the harp rings on (-7.7 dB).
123. **Harp.** Plucked, rings long, nearly harmonic (gut and nylon: little stiffness), nothing
     over 5 kHz, no damper at the note's end: notes overlap into a wash. Detector: as 122 with
     long decays; the absence of a note-off is its mark.
124. **Piano.** Struck, stiff strings: partials stretched by `(1 + B h^2)^(1/2)` (53), two and
     three strings a key beating, a double decay (fast then slow), a damper's stop. Detector:
     the stretched comb fits and the harmonic one does not; `B` by the key says it is a piano
     and how long its strings are.
125. **Clarinet.** A closed cylinder: the even partials weak in the low register (2 and 4
     far under 1, 3 and 5). In `W` its column is close to orthogonal to the others' on the even
     rows. Detector: the ratio of even to odd partials under the break; above it, the formant.
126. **Oboe.** A narrow cone, a double reed: every partial, the strongest not the first, energy
     up to 5 kHz (-14.7 dB there, the most of the sustained ones), formants near 1.1 and
     2.7 kHz that stay as the pitch moves. Detector: source-filter NMF (6) with the oboe's
     fixed filter.
127. **Bassoon.** As the oboe two octaves down: a weak fundamental, a formant near 500 Hz,
     dry low staccato. Detector: (6) with its filter; against the trombone the formant does
     not move with loudness as a brass's brightness does.

The owner again, 2026-12-08: "triangle is also quite distinctive from orchestral instruments,
perhaps also double bass lower notes". Measured the same way (the triangle against any note of
any instrument; the double bass on E1, A1, C2 against the piano, harp, tuba, bassoon and cello
there, and on F2, C3 for contrast):

| instrument | likeness | nearest |
|---|---|---|
| triangle | 0.25 | cymbal |
| bassoon, C2 and F2 | 0.37 | piano |
| double bass, E1 to C2 | 0.67 | tuba |
| cello, C2 and F2 | 0.78 | double bass |
| tuba, E1 to C2 | 0.79 | piano |
| double bass, F2 and C3 | 0.86 | viola |

Both hold. The triangle is as far from everything as the cymbal is (and the cymbal is its only
neighbour). The double bass is notable on its low notes (0.67) and not above them (0.86, where
the cello and viola are close): "lower notes" is the right limit. The bassoon's lowest notes
come out more notable still (0.37) than its middle (0.64).

128. **Triangle.** A bent steel rod: a few dozen inharmonic partials from about 4 kHz to over
     16 kHz, each ringing for seconds, energy over 5 kHz at -0.9 dB of the total. Against the
     cymbal: lines, not noise. Detector: ESPRIT in the top bands (47) finds a sparse set of
     long-lived poles with no comb; the spectral flatness within those bands tells it from the
     cymbal. No pitch is written for it: one line, a rhythm.
129. **Double bass, low notes.** Fundamentals of 41 to 65 Hz: only the tuba, the
     contrabassoon, the piano and the harp are there with it, and of those only the tuba
     sustains. A comb spaced under 65 Hz that is driven through the note (level at 0.6-1.0 s
     +1.8 dB against the start: the bow) is a double bass or a tuba; against the tuba the
     bowed string keeps its partials up to a kilohertz or two where the tuba's have fallen (to
     be measured). The band needs its own care: at E1 a semitone is 2.4 Hz, so the pitch is
     read from partials 2 to 10 (116) and the start is slow, a wave's length or two.

130. **The double bass alone, or doubled by the cello an octave above.** The owner,
     2026-12-08: "often double bass is double octave higher with cello -- worth to explore if
     double bass is alone or doubled". It is the octave problem of section 0 in its purest
     form: every partial of the cello falls on an even partial of the bass. Tried
     (`trials/notable/mkdbl.py`, `dbl.py`: the bass on A1, C2, E2 alone and with the cello an
     octave up, dry and in the hall; partials 1 to 12 of the bass read between 0.8 and 2.8 s):

     | | even over odd partials, alone | doubled | rise |
     |---|---|---|---|
     | A1 dry | -3.3 dB | +3.7 dB | 7.0 dB |
     | C2 dry | -7.3 dB | -5.3 dB | 2.0 dB |
     | E2 dry | +3.5 dB | +10.8 dB | 7.3 dB |
     | A1 hall | +3.0 dB | +12.5 dB | 9.5 dB |
     | C2 hall | -7.1 dB | -1.3 dB | 5.8 dB |
     | E2 hall | +1.0 dB | +9.7 dB | 8.7 dB |

     The even partials rise by 2 to 9.5 dB when the cello is there: every case, but the bass's
     own balance moves by 11 dB from note to note (the body's resonances), so the balance alone
     decides nothing: it must be read **against the bass's own template for that note** (106),
     and then the doubling is a rank-two fit against a rank-one fit, the test of 46. Two other
     witnesses were looked at and did not decide in this crude trial: the wobble of the even
     partials against the odd (two players' vibratos and tunings beat on the shared partials
     only: clear on C2, 2.3 to 8.0 dB dry, not on A1 and E2, where the odd ones wobbled more
     too), and the stereo place of even against odd partials in the hall (moved by 2.3 dB on
     C2, 1.6 dB on A1, 0.4 dB on E2). Both deserve a proper measurement (the partials' phases,
     not their levels: two sources on one frequency give a beating phasor; one gives a steady
     one). The score's prior is strong here and honest to use: in classical writing the basses
     double the cellos far more often than not, and the written part is then one line, "Vc. e
     Cb.", whichever is found.

The owner, 2026-12-09: "unpitched wooden percussion, plucked strings, and struck mallet
instruments, woodblocks and castanets, snare drum, xylophone, temple blocks, claves, celesta
also, pizzicato strings, staccato brass (trumpet and trombone), and bassoon staccato are also
nice transients to find". Measured (`trials/transients/`: 25 instruments, notes of 0.1 s, dry;
the rise is the time from 10 % to 90 % of the peak in the band over 2 kHz, where a period does not
blur it; the likeness is over the first 0.3 s; temple blocks are not in the kit and were not
rendered):

| instrument | rise over 2 kHz | to -20 dB | likeness | nearest |
|---|---|---|---|---|
| woodblock | 0.0 ms | 191 ms | 0.60 | celesta |
| castanets | 0.4 ms | 8 ms | 0.48 | claves |
| claves | 0.5 ms | 79 ms | 0.52 | xylophone |
| xylophone | 0.5 ms | 121 ms | 0.37 | marimba |
| marimba | 0.5 ms | 343 ms | 0.80 | celesta |
| celesta | 0.6 ms | 119 ms | 0.87 | marimba |
| glockenspiel | 0.7 ms | 527 ms | 0.05 | tubular bells |
| tubular bells | 0.7 ms | over 2.5 s | 0.44 | trombone |
| vibraphone | 0.9 ms | 114 ms | 0.78 | flute |
| triangle | 0.9 ms | 648 ms | 0.36 | cymbal |
| piano | 1.6 ms | 154 ms | 0.81 | harp |
| oboe, staccato | 6.4 ms | 68 ms | 0.57 | trumpet |
| harp | 10.2 ms | 101 ms | 0.83 | piano |
| bassoon, staccato | 12.3 ms | 88 ms | 0.56 | trombone |
| cymbal crash | 12.4 ms | 925 ms | 0.36 | triangle |
| snare drum | 13.8 ms | 41 ms | 0.45 | harp |
| cello, staccato | 17.1 ms | 374 ms | 0.75 | marimba |
| trumpet, staccato | 21.5 ms | 141 ms | 0.83 | trombone |
| pizzicato strings | 25.9 ms | 176 ms | 0.75 | timpani |
| horn, staccato | 33.1 ms | 197 ms | 0.77 | marimba |
| trombone, staccato | 42.1 ms | 119 ms | 0.82 | trumpet |
| flute, staccato | 47.9 ms | 76 ms | 0.78 | clarinet |
| clarinet, staccato | 61.8 ms | 47 ms | 0.72 | flute |
| violin, staccato | 74.4 ms | 143 ms | 0.77 | piano |

Read with care: the harp, the pizzicato and the timpani have almost nothing over 2 kHz (-32 to
-44 dB of their sound), so their rises here are of a remnant, not of the note; they need the
measure in their own band. What stands: wood and bars rise in under a millisecond; the piano in
under two; the oboe and the bassoon are the fastest of the winds, as the owner says of the
bassoon; the staccato brass take 20 to 40 ms and are alike to each other (0.82), notable as
events more than as colours. The cymbal's top builds over 12 ms (the plate passes its energy
upward) and the snare's over 14 ms (the wires answer the head).

131. **Wooden clicks: woodblock, temple blocks, claves, castanets.** One or two modes,
     excited in a fraction of a millisecond, gone in 8 to 190 ms; no pitch written. Detector: the
     matched filter of 101 in the bank's top channels, where its time resolution is finest;
     then one to three poles. Which wood it is: the modes' frequencies and decays (castanets
     the shortest, the block the longest and lowest).
132. **Snare drum.** A head's modes for some tens of milliseconds under a burst of wire
     noise that starts a little later and outlasts them. Detector: a low click and a noise band
     with those two time constants: a rank-two atom (10). Rolls are trains of them: one event,
     a tremolo sign.
133. **Bars: xylophone, marimba, glockenspiel, vibraphone, celesta.** A bar's modes stand in
     fixed ratios set by its undercut (marimba and vibraphone 1 : 4 : 10, xylophone 1 : 3 : 6,
     glockenspiel the plain bar's 1 : 2.76 : 5.4): a three-pole set in a known ratio per
     instrument, rise under a millisecond, the upper modes gone first. The glockenspiel is the
     most notable tone measured at all (0.05). The marimba and the celesta are close to each
     other (0.80 to 0.87): told apart by decay and register. The vibraphone's motor is a common
     slow amplitude line on all its notes (the form of 85).
134. **Staccato winds and brass.** Short driven notes: a start and an end 50 to 150 ms apart.
     Detector: the event model (93) with both edges found at once; the oboe's and bassoon's
     edges are sharp enough (6 to 12 ms) to anchor the beat as the percussion does.
135. **The clicks are the room's own probes.** A castanet is gone in 8 ms: everything heard
     after it, in its bands, is the room's answer to an impulse, with no instrument's ringing
     mixed in. Every wooden click, staccato chord and snare stroke in the piece is a
     measurement of the kernel `k_f(tau)`, direct sound, early reflections and tail together.
     Stack them (70, 71): this is the well-conditioned way to the room that the trials lacked,
     and the first use of the transients, before any note is read. On an old disc the same
     clicks give the chain's response.
136. **Transients as the time's anchors.** Starts known to a millisecond: the beat grid
     (102) is fitted to these first, and the soft-edged notes (strings, horns) are then placed
     on a grid that already exists, where their own starts (30 to 75 ms of rise) could not
     have fixed it.

The owner, 2026-12-09: "xylophone, marimba and vibraphone are also quite easy to tell apart
from the mass harmony". Measured on notes of a second against the sustained instruments alone
(`trials/notable/dist.py`, its last table):

| instrument | nearest sustained | nearest struck or plucked |
|---|---|---|
| glockenspiel | 0.10 (trumpet) | 0.07 (tubular bells) |
| xylophone | 0.53 (flute) | 0.43 (celesta) |
| marimba | 0.71 (clarinet) | 0.80 (celesta) |
| vibraphone | 0.81 (violin) | 0.85 (celesta) |
| celesta | 0.91 (clarinet) | 0.90 (marimba) |

The xylophone stands apart by this measure too; the marimba, the vibraphone and the celesta
do not, and that is the measure's fault more than the instruments': a bar's sound is almost one
partial (the next modes at 4 and 10 times are weak and soon gone), and a picture's cosine sees
one strong line where the flute's and the clarinet's fundamental also is. What tells them from
the harmony is not in that number: the start (0.5 to 0.9 ms against 20 to 75 ms), the fall with
no driving (each note a pole that only decays), the **absence** of partials 2 and 3 where
every blown and bowed tone has them, and the modes at 4 and 10 where those have none. Entry 133's
detector uses exactly these; the likeness measure should be replaced by one that weighs the
first 30 ms and the partial structure (to do, with 106's principal angles).

137. **Hysteresis: what has been found is expected again.** The owner, 2026-12-09: "it feels
     like such detection should have some amount of hysteresis in finding an instrument similar
     to what it has already found". In the model's terms: an instrument's presence is a state
     with memory (25, 97), and the threshold for one more note of an instrument already playing
     is lower than for the first note of a new one; equally its register, its place between
     the channels, its decay, its pulse. Two passes: a strict one finds what is sure and from it
     the instrument's profile; a loose one accepts weaker events only where they fit.
     Tried crudely on the Sugar-Plum Fairy's celesta (`trials/sugarplum/hyst.py`; 20 melody
     notes; "others" counts every other note reported in the melody's register, true chord
     notes among them):

     | pass | melody notes found | others |
     |---|---|---|
     | strict alone (12 dB of prediction failure) | 11 | 6 |
     | loose alone (3 dB) | 18 | 32 |
     | loose, where the stereo place and the ringing fit the sure notes' | 16 | 29 |
     | loose, on the pulse the sure strikes set (within 45 ms) | 14 | 11 |

     Neither profile earned its keep. The stereo place does not mark this celesta (left over
     right -0.4 dB with a spread of 4.5 dB: the centre, and a channel shared with the strings
     reads noisily); a rigid pulse (286 ms fitted, the true step nearer 277 ms and moving) drifts
     off the notes within seconds. The idea stands, the features were the wrong ones: what
     should carry the memory is the instrument's template for the key (its partials and decay,
     106), a pulse that is tracked and allowed to drift (102, `src/beatgrid.h`), and the line
     itself (the next melody note is near the last one). To be done with those.

138. **A note is assumed if assuming it lowers the entropy.** The owner, 2026-12-09: "to make
     it easier to find it on the next beats/bars if it found it on the previous -- it is enough
     to assume it if assuming reduces entropy from the signal if subtracting the note leads to
     an entropy reduction". This is the right form of 137 and of every threshold above
     (minimum description length): the recording is coded as notes plus a remainder; a note is
     kept when the bits the remainder loses exceed the bits the note costs. The remainder's
     entropy, for a Gaussian remainder, is the sum over time-frequency cells of the log of its
     power (the Itakura-Saito measure of 3). The **hysteresis is the code length**: a note of an
     instrument, key, beat already seen is probable, so its code is short, and it needs to
     explain less to be worth assuming; a new instrument's first note costs many bits and must
     explain much. No threshold is tuned: the prior is the only knob, and it is learned from
     what was found (and from scores).
     Tried crudely (`trials/sugarplum/ent.py`): a candidate strike's note modelled as one
     decaying phasor in its own channel, over its ring (to 0.6 s) and both stereo channels,
     on top of what already rang continued; bits saved = the channel's independent samples times
     the log ratio of the power before and after subtracting. The sure notes save a median of
     44 bits, the other candidates 10: it does separate them. As a detector it is not yet better
     than the plain strike test (at a cost of 60 bits a note: 10 of the 20 melody notes with 10
     others; with notes like recent ones at 20 bits: 11 with 15; the strike test alone: 18 with
     32, or 11 with 6). Why: the note's model is far too small. One phasor in one channel is a
     few dozen independent samples; a celesta note's true footprint is a second of ringing, its
     partials, the hammer's click, the neighbouring channels and the room's tail, thousands of
     samples, against which the note's cost is nothing and the question becomes how well the
     model fits. And a re-struck key is explained away by the continuation. The criterion needs
     the rendered note (pajupilli's celesta on that key through the fitted room, 103, 105) as
     what is subtracted. To be done with that.

The general rule behind the list: a tone is notable when (a) its excitation is one impulse, so
that after the start it is a sum of falling poles and the event model (93) is exact, or (b) its
column in `W` is far in angle from every other's. The blended instruments are neither: driven
all through the note, and close in angle (0.88 to 0.91 among the brass and the flute). They are
left for last, to stereo position (66), to the octave test (46) and to the score's prior.

Order of peeling, then: cymbals and triangle; bells and timpani (inharmonic sets); the struck and plucked
strings (piano, harp, pizzicato); the reeds; the lowest octave (double bass, bassoon); the rest.

## The mathematician's opinion

What I would build, in order, and why:

1. **115 and 106 first**: the conditioning map and the principal angles. They cost little and
   say which of the rest can work at all, in which registers.
2. **135 with 70, 71, 73**: the room from the piece's clicks and staccato notes first, then from
   all offsets and onsets by rank-one stacking, the kernel of low rank over bands. It answers the trial's failure (the kernel did not find the
   room) without needing the notes first.
3. **93 with 10**: notes as events with an onset atom, so that `H` is sparse in the strict sense
   and the kernel cannot be absorbed.
4. **46 as the octave test, with 27 or 113 as its cheap form**: a statistical decision at
   octaves instead of a threshold.
5. **47 with 98**: partials as poles in the rotator bands, pitch offsets by the Jacobian: fine
   pitch, vibrato and fast low notes beyond the spectrogram's limit.
6. **100**: transport as the cost where our instruments differ from the recording's.
7. **65, 57, 66** on modern stereo recordings: coherence against the tail, null steering and
   the phase slope for parts.
8. **103 to 107** as the verifying loop: superposition of renders, peeling in the order of
   section K (the notable tones first), the instrument fitted with the notes.
9. **85, 87, 88, 118** when the old discs come.

What I do not expect to work here: 59 to 61 beyond duos (two channels, many instruments); 75 in
its convex form (size); 80 as more than a diagnostic; 68 unchanged (tried).

The one structural fact to keep in view: the problem is linear in each factor and the data
outnumber the unknowns by hundreds to one. It is not an under-determined problem. It is an
ill-conditioned one in a few known directions (octaves, unisons, the product of chain and
timbre, speed and key), and each of those has a specific witness that breaks it.
