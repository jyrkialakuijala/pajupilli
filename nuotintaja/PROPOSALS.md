# 500 proposals for better MusicXML from a wav (2026-12-10)

The owner asked for 500 proposals: be creative; read the papers; think as a mathematician inverting a
hard problem, and as a conductor or a lover of classical music who knows every instrument's sound,
even through a thick porridge of sound. The proposals are written against where nuotintaja stands now:
- stems from pajupilli;
- the two-sided level fit (`vfit.py`);
- Zimtohrli on the mean of paired takes;
- the church room and the chain;
- the Mozart 40 opening at A = 459, Zimtohrli 0.01994.

Numbers in brackets point to related proposals. The references are at the end.

Each proposal is followed by three variations, a–c (2026-12-11, on the owner's ask). They go at the same
aim another way: another method or estimator, another scope (another family, time scale, the written score,
pajupilli or the judge), or a musician's angle, an inversion or a cheap test.

## A. The room, read from the decays of transients (1–35)

The owner: "the decay of transients should define the evaluation of the response of the room -- then that
decay should be used to model the reverb removal from the room -- today the reverb removal removes the
strings and then there is nothing left for real strings to play". The README already shows the symptom.
In the fit, the recording falls about 25 dB/s while a note is held and 6 dB/s after its end, against
1 and 0 dB/s for the renders. The church (RT60 4 s) supplies a sustain that the recording does not
have, and the fit pays for it by turning the notes down.

1. **The room from free decays.** After every sharp end (a staccato chord, a rest after a forte, a wind
   release), fit the fall of each octave band over 50–400 ms. A note can stop more slowly than the
   room lets it but never faster, so the room is the fastest falls: take the 10th percentile of the
   decay times, not their mean. Kendrick et al. likewise keep the fastest-decaying segments.
   - *a.* **Lower envelope by quantile regression.** Pool all ends per octave band and fit a linear quantile
     regression (tau 0.1) of log energy against time since the end. The slope is the room's fastest fall, and
     a bootstrap over ends gives its interval.
   - *b.* **Per-family probes.** Read the fastest falls separately after wind releases, after the strings'
     detached eighths and after the basses' quarters. The room must agree across them; a family that falls
     slower is showing its own release, not the room.
   - *c.* **Falsify on a render.** Run the same 10th-percentile reading on the transcription rendered in the
     church. If it does not return about 4 s per band, the estimator sets the number, not the room.
2. **Schroeder backward integration** on the isolated decays, to tell the early decay time (EDT, the
   first 10 dB) from the late RT60. Halls differ in both, and pajupilli's rooms set both.
   - *a.* **Noise-compensated integration.** Subtract the band's noise energy before integrating and truncate
     where the decay meets the floor (Lundeby et al. 1995). Without this the late slope bends flat and RT60
     reads long.
   - *b.* **EDT by level.** Compare EDT after the forte's chord ends (about 19 s) with EDT after the quiet
     opening's ends. A linear room gives the same value; a level-dependent EDT points to the compressor of 27.
   - *c.* **Clarity instead of RT.** From the same integrated curves compute C50 and C80 per band. They
     describe what a listener hears as clarity, and they map directly onto pajupilli's early/late balance.
3. **Maximum-likelihood decay fits.** Ratnam et al. (2003), or the closed-form estimator of Löllmann,
   Brendel and Kellermann (2018). Both fit an exponentially damped noise model to candidate decays,
   are unbiased, and reach the Cramér–Rao bound.
   - *a.* **Bayesian decay fit.** Put a log-normal prior on RT per band (centred near 2 s for a concert hall)
     and sample the posterior from all candidate decays. The uncertainty then carries into the room choice (7,
     63).
   - *b.* **Mixture with a held note.** Model each candidate as damped noise plus an outlier component for a
     note that keeps sounding. A cello note held under a violin release then no longer stretches the fit.
   - *c.* **Cross-check with blind estimators.** Run a speech-trained blind RT estimator from the ACE
     Challenge (Eaton et al. 2016) on the same file as a second opinion. Trust it only where it agrees, since
     music is not speech.
4. **Two-slope decays.** Fit a double exponential: a stage shell and a hall are coupled spaces. The
   25 dB/s and 6 dB/s readings hint at two processes, note shape and room.
   - *a.* **Count slopes by evidence.** Use Bayesian model selection for the number of decay slopes (Xiang and
     Goggans 2001). Let the evidence choose one, two or three exponentials per band.
   - *b.* **Split by time after the end.** Treat the first 100 ms after an end as the release (bow lift,
     string damping) and fit the room only after it. Test whether the 25 dB/s lives entirely in that first 100
     ms.
   - *c.* **Coupled room in the render.** If two slopes hold, render a small stage room in series with a
     larger hall (30) and check that the render's decay reading shows the same two slopes at the same knee.
5. **The noise floor per band** from the recording's quietest 5 % of frames. Stop each decay fit
   10 dB above it.
   - *a.* **Minimum statistics.** Track a time-varying floor per band with Martin's (2001) minimum statistics.
     It follows ventilation or tape hiss that changes over the 22 s, which one global 5 % cannot.
   - *b.* **The codec's floor.** The copy is cut at 14 kHz: treat bands above it as noise only, and give the
     bands just below the cut a codec-shaped floor instead of a room tail.
   - *c.* **Test the 10 dB margin.** Add pink noise at the measured floor to a render and refit its decays. If
     the RT read drifts by more than 5 %, the margin above the floor is too small.
6. **RT60 as a smooth function of frequency.** Air and walls take the highs. Compare the curve with
   pajupilli's `rtHigh = rt/3`.
   - *a.* **Sabine with air absorption.** Fit RT(f) = 0.161 V / (A(f) + 4 m(f) V) with m(f) from ISO 9613-1 at
     20 °C and 50 % RH. Two or three parameters replace a free curve.
   - *b.* **Bass ratio for the basses.** Read the 63–250 Hz RT where cellos and basses sit, and compare the
     bass ratio (low RT over mid RT, Beranek's warmth) with pajupilli's bass RT. Halls usually give 1.1–1.3.
   - *c.* **Smoothness penalty.** Fit RT per third octave with a second-difference penalty (a penalised
     spline), so noisy bands borrow from their neighbours instead of jumping.
7. **Choose the room by the decay match, not by Zimtohrli.** Render the same score in every room, read
   the same decay statistics from each render, and take the nearest room. Zimtohrli prefers the church
   because its tail fills notes the transcription lacks: a wrong room hides wrong notes.
   - *a.* **Whole distributions.** Compare the full distribution of per-end decay rates (a Wasserstein
     distance per band), not only the 10th percentile, between each render and the recording.
   - *b.* **Search between rooms.** pajupilli already interpolates rooms; search the continuous mix between
     hall and church for the best decay match instead of taking the nearest named room.
   - *c.* **Ask the ear.** Play the owner the same 10 s in the two nearest rooms, cut so a phrase end falls at
     2 s, and let him say which hall sounds like the recording.
8. **A measured room in pajupilli:** `PJ_ROOM_RT60` and an RT per octave, so the recording's own room
   can be rendered instead of the nearest named one.
   - *a.* **Stochastic impulse response.** Synthesise an impulse response from per-band RT and DRR as
     exponentially decaying noise per band, and convolve the dry render with it. Simple, and exactly the
     measured decay.
   - *b.* **Absorptive FDN.** Set the attenuation filters of pajupilli's feedback delay network per octave
     from the measured RT (Jot and Chaigne 1991). The room stays a native, cheap knob.
   - *c.* **Room in the output file.** Write the measured RT per octave into the MusicXML's miscellaneous
     fields under identification, so a later pajupilli render uses it without the nuotintaja pipeline.
9. **The direct-to-reverberant ratio (DRR)** from the jump at each onset against the level of the
   late field. It sets the microphone distance.
   - *a.* **Early energy fraction.** Per sharp onset, compare the energy in the first 5 ms with that note's
     later tail energy, and take the median over the forte chords where onsets are cleanest.
   - *b.* **DRR per section.** Front violins have a higher DRR than horns at the back. Estimate DRR per
     section from onsets where that section leads and set pajupilli's seat distances from it.
   - *c.* **Cross-check by coherence.** Compare with the coherence-based estimate of 22. A disagreement points
     to spot microphones mixed in or to a compressor that lifts the tails.
10. **Early reflections** (pre-delay, the first 10–40 ms reflections) from the autocorrelation of the
    onset envelopes.
    - *a.* **Cepstral peaks.** Look for peaks in the cepstrum of onset segments at 5–40 ms quefrency: stage
      floor and side-wall reflections show as discrete lines.
    - *b.* **Image sources instead of estimates.** Take early reflections from a shoebox image-source model of
      a plausible hall (for example 42 x 26 x 17 m, no small integer ratios) rather than reading them from
      noisy data.
    - *c.* **Test whether it matters.** Render with and without early reflections. If Zimtohrli and the decay
      reading move less than the seed noise, drop the item.
11. **The room as a known linear operator in the power domain:** Y(f,t) = Σ_k h(f,k) X(f,t−k), with h
    built from the measured RT. The notes X are fitted under it, so the tail belongs to the room and
    the sustain to the notes.
    - *a.* **NNLS deconvolution.** With h(f,k) = (1 - a_f) a_f^k the room is a first-order recursion in power
      per band. Fitting X is then a small nonnegative least-squares problem per band.
    - *b.* **Kalman smoother.** Model each band's power as a state that decays by a_f per frame plus a
      nonnegative input. A Kalman smoother gives X with an uncertainty per cell, usable as a fit weight.
    - *c.* **Check on the violas.** The violas' eighths at the start are the test: the deconvolved X must show
      eight separate pulses per bar at the right pitch, not a held band.
12. **Fix h before fitting the notes.** In `joint.py` a free kernel found an RT of 0.2–0.5 s because
    the free activations took the tail. A measured kernel can't be stolen.
    - *a.* **Prior instead of a fixed kernel.** Let h move under a tight prior around the measured RT (log RT
      within about 10 %), so small calibration errors can be absorbed without the tail being stolen.
    - *b.* **Block coordinate descent.** Fix h, fit the notes, then refit h only on the residuals after note
      ends, and repeat. The steal cannot happen because h never sees held-note cells.
    - *c.* **Measure the trade.** Run `joint.py` with h fixed at 0.5 s and at 2 s and compare the activations'
      sustain. How much the notes change shows how strongly room and notes trade.
13. **Late-reverberation spectral subtraction** (Lebart et al. 2001) with the measured RT, as an
    analysis view: it shows the held notes apart from their tails.
    - *a.* **Weighted prediction error.** Use WPE (Nakatani et al. 2010), a multichannel linear-prediction
      dereverberation, as a stronger view that uses both channels.
    - *b.* **Only for ends.** Use the subtracted view only to place note ends and durations. Levels stay
      fitted on the full signal with the room in the model.
    - *c.* **A listening check of the RT.** Give the owner 10 s of the dereverberated excerpt. If the strings
      sound thin or warble with musical noise, the RT used is too long.
14. **Nonnegative convolutive transfer function plus NMF** (Mohammadiha and Doclo 2016): notes as
    NMF, the room as a nonnegative convolution per band. Their "integrated" cost (one objective)
    beat weighted sums.
    - *a.* **Score-informed start.** Start the activations from the current transcription and the templates
      from pajupilli stems per instrument and pitch. The NMF then fills in only what the room model leaves.
    - *b.* **Choose the divergence.** Compare Itakura–Saito (beta 0) with KL (beta 1). IS is scale-invariant
      and treats quiet tails as fairly as the forte.
    - *c.* **One room, many stems.** Run the convolutive model per family stem rather than on the mix, with
      one shared room kernel, so families cannot trade energy through the room.
15. **Residual maps with the room in the model.** Positive residuals are missing notes, negative ones
    are notes too loud or too long.
    - *a.* **Significance maps.** Divide each residual by the take-to-take spread from paired renders and show
      only cells beyond 2 sigma. Seed noise then stops looking like a missing note.
    - *b.* **A conductor's reading.** Lay the residuals over the bar grid: a positive stripe at one pitch
      across several bars of the violas' accompaniment is a missing inner voice; a negative blob at the forte
      is overplayed brass.
    - *c.* **Loudness residuals.** Compute residuals in sones (48): 6 dB missing at 50 Hz matters much less to
      the ear than 6 dB at 2 kHz.
16. **Dry stems and one room operator.** Render each stem dry once and apply the measured room
    kernel in the analysis domain. One stem library then serves any room, and a room change costs no
    renders.
    - *a.* **Test linearity first.** pajupilli's room may have time-varying parts (diffusion noise, 64). Check
      that a room render equals the dry render convolved with the kernel within seed noise before trusting the
      shortcut.
    - *b.* **A kernel per seat.** Keep one kernel per seat or section (34), so dry stems keep their positions
      and DRR.
    - *c.* **Cache in the power domain.** Store dry stems as band power per frame and apply h as a recursion
      per band. A room sweep then costs milliseconds instead of renders.
17. **Separate the note's own fall from the room's.** The 25 dB/s fall while held may be note shape:
    detached Classical eighths and bell-like strokes. The note envelope must be a parameter, or the
    room reading takes it.
    - *a.* **Decay per articulation.** Give each note a decay rate by articulation class (detached eighth,
      slurred, held) and fit it jointly with the room. Only falls shared by all classes belong to the room.
    - *b.* **Performance practice.** Classical playing tapers notes (bell shape, messa di voce). pajupilli's
      strings bell articulation (Classical 0.3) can be fitted here instead of letting the room take the fall.
    - *c.* **Steady notes as a test.** Find long held wind chords, where the note shape should be flat. If
      they also fall 25 dB/s, the cause is room or compressor, not note shape.
18. **A note's end is where the fall gets faster than sustain.** A held bowed note keeps its energy,
    and after its end the band can fall no faster than the room. The end is where the measured
    curve leaves the sustain and joins the room's decay.
    - *a.* **Change-point detection.** Run PELT or Bayesian online change-point detection on each band's
      log-energy slope. The change from near 0 dB/s to the room's rate marks the end.
    - *b.* **Family cues at the end.** Bowed notes end with a short bow-lift noise and winds with a tongue
      stop. A brief broadband click at the candidate end confirms it per family.
    - *c.* **Style prior on lengths.** In Molto allegro, written quarters are often played at about two thirds
      of their length. Put the end prior at that fraction and let the data move it.
19. **Energy above the room's decay curve after an end** is a new note or a continuing one. These are
    exactly the strings the current fit gives to the room.
    - *a.* **Likelihood ratio.** Compare the likelihood of the observed energy under pure room decay with room
      plus a note. Fix the threshold at a known false-alarm rate measured on renders.
    - *b.* **Harmonic check.** Test whether the excess has a harmonic comb. If it does, give it to a pitch; if
      not, it is noise or room error.
    - *c.* **Inner voices first.** The violas' eighths and second violins under the melody are the likeliest
      lost notes. Start in the viola range C3–A4 and in the second violins' range.
20. **Calibrate on subito pianos and general pauses:** a sudden drop over all bands is the cleanest
    decay in a piece.
    - *a.* **Detect them.** Find frames where every band drops more than 15 dB within 100 ms. These are the
      cleanest decays, if any exist in the excerpt.
    - *b.* **List them from the score.** The opening has few general pauses. Phrase ends and chord ends near
      the forte are the candidates; list them from the aligned score (39).
    - *c.* **Look beyond 22 s.** If the excerpt has none, take the room from a longer file of the same
      recording, for example the movement's final chords.
21. **Wind releases as decay probes.** A wind note stops crisply (no bow, no string ringing), so the
    fall after a flute or oboe release is the room alone.
    - *a.* **Bands owned by one wind.** Use bands where the releasing wind dominates, such as the flute's
      second and third harmonics above the strings, and measure the room only there.
    - *b.* **Skip the breath.** Winds release with a short breath tail. Start the fit 30 ms after the release.
    - *c.* **Calibrate on pajupilli.** Render a lone flute and oboe release in the church and read the decay.
      The reading must return the church's RT, or the wind's own release is in it.
22. **Inter-channel coherence per band.** The direct sound is coherent between the channels and the
    late field isn't. The coherence over time gives a DRR map, a "reverb map".
    - *a.* **Coherent-to-diffuse ratio.** For a diffuse field the coherence of a spaced pair follows sinc(2 pi
      f d / c). Subtract that model to estimate the coherent-to-diffuse ratio (Schwarz and Kellermann 2015).
    - *b.* **A confidence weight.** Coherence is high where one section dominates. Use it to weight
      section-level fits, so mixed cells say less.
    - *c.* **Read the microphones first.** Near-unity coherence at low frequencies means a coincident pair; a
      falling sinc means spaced omnis. Pick the diffuse model accordingly.
23. **Mid/side:** the side channel is mostly reverberation. S/M per band and frame estimates the
    reverberant share.
    - *a.* **Per-band side share as a prior.** The long-term S/M ratio per band gives a prior reverberant
      share for each band, which 24 can use as a starting weight.
    - *b.* **Principal component split.** Eigen-decompose the 2 x 2 covariance per band and frame: the
      principal part is direct, the rest diffuse, as in ambience extraction for upmixing (Avendano and Jot
      2004).
    - *c.* **Measure the render too.** Take the same S/M reading on the church render. If its side share is
      clearly higher than the recording's, the room is too wet, without any decay fit.
24. **Weight the note fit by the direct share** (from 22–23): the cells where the direct sound
    dominates say most about notes.
    - *a.* **Soft weights.** Use w = DRR / (1 + DRR) per cell, so no cell is thrown away and direct cells
      count most.
    - *b.* **Attack windows.** Weight the first 50–100 ms of each note more, as a player knows an instrument
      and its pitch from the attack.
    - *c.* **Split the evidence.** Use the reverberant cells for the room and the direct cells for the notes.
      Two disjoint data sets cannot double count.
25. **A "recording room" in pajupilli** from the measured volume, RT, bass RT and DRR, used for the
    stems and for judging.
    - *a.* **Sabine inverse.** From RT and DRR derive the critical distance and a volume through Sabine's
      formula. Set pajupilli's room sides from it with no small integer ratios.
    - *b.* **A known hall as prior.** If the recording's hall can be named, use its published data (Beranek,
      Concert Halls and Opera Houses) as the prior for RT and volume.
    - *c.* **Judge in both rooms.** Judge candidates in the recording room and in the church. Where the winner
      changes, the room is steering the transcription.
26. **The copy's processing.** The recording is a coded copy (cut at 14 kHz) and may be compressed.
    Mastering compression shortens decays and flattens the forte. Estimate it from the level
    statistics before reading the room.
    - *a.* **Crest factor and histogram.** Peak-to-RMS per second and the shape of the top of the level
      histogram show limiting: a hard edge means a limiter.
    - *b.* **Codec artefacts.** Look for pre-echo before sharp onsets and spectral holes. Pre-echo smears the
      onsets that 9 uses.
    - *c.* **Simulate the copy.** Code a pajupilli render with a similar codec and the same 14 kHz cut, and
      check how much Zimtohrli moves from that alone.
27. **A compressor in the chain.** The forte measures 5–13 dB short at 19–21 s, yet Zimtohrli
    doesn't want it louder. That is the signature of a mastering compressor. Fit a threshold and
    ratio from the level histogram, and apply them to the render before judging.
    - *a.* **Match level distributions.** Map the render's 50 ms level distribution onto the recording's
      (histogram matching). The slope of the map above the knee is 1 / ratio.
    - *b.* **Time constants from the forte.** A compressor's attack and release show as a dip just after the
      forte's first chord near 19 s. Fit them from that envelope.
    - *c.* **The orchestra's forte.** Classical players may play a lighter forte. A softer forte is also
      darker, while a compressor keeps the brightness: check the spectral tilt of the forte against louder
      renders.
28. **The chain as EQ, compressor and room** in that order, each fitted from its own evidence: the
    long-term spectrum, the level statistics, the decays.
    - *a.* **Physical order.** Acoustically the room comes first, then the microphones, EQ and compressor. Fit
      that order and the stated one and compare their decay readings.
    - *b.* **Joint likelihood.** Fit the three stages jointly with one likelihood over all three kinds of
      evidence, not one after another, so no stage absorbs another's error.
    - *c.* **Engineer's priors.** Classical engineers use gentle EQ and slow bus compression (about 2:1). Put
      priors there and let the data overrule them.
29. **The hall's noise** (audience, ventilation) as a stationary noise term, so that quiet passages
    aren't filled with notes.
    - *a.* **Stationary plus sparse.** Ventilation is a stationary low hum; coughs are sparse transients.
      Model a stationary term plus a sparse term, and keep both out of the notes.
    - *b.* **Add it to the renders.** Add the estimated noise to each render before judging, so quiet passages
      match without extra notes.
    - *c.* **Mask near the floor.** Leave out of the fit every cell within 3 dB of the noise estimate.
30. **A two-stage room:** the stage gives the early part, the hall the late. Two kernels per band.
    - *a.* **Stage per seat, hall shared.** Give each section its own stage kernel and share one late hall
      kernel. Seating then shapes only the early part.
    - *b.* **Fit the mixing time.** Fit the crossover from early to late (around 50–100 ms) as a parameter
      instead of fixing it.
    - *c.* **Hear the stage.** Stage reflections make strings warmer and closer. Give the owner an A/B of the
      strings' opening with and without the stage part.
31. **Validate the room estimator on pajupilli renders of known rooms.** It must read the church as
    4.0 s and the hall as 1.8 s from music, not from impulses.
    - *a.* **A grid of rooms.** Read renders at RT 1, 1.5, 2, 3 and 4 s and plot read against true per band.
      The bias curve corrects later readings.
    - *b.* **With the chain on.** Repeat with a compressor and codec on the renders. A robust estimator must
      keep its readings.
    - *c.* **Other music.** Run it on the strings test renders in /home/jyrki/midi/strings, so the estimator
      is not tuned to the density of one piece.
32. **Run the estimator on the render of the transcription and on the recording,** with the same
    method and the same piece. The difference is the room error, free of method bias.
    - *a.* **Correct by the ratio.** The ratio of render reading to true RT is the method's bias. Divide the
      recording's reading by it.
    - *b.* **A per-band map.** Show the render-minus-recording difference per band and per decay. A low band
      off alone is a bass RT problem, not the whole room.
    - *c.* **Iterate to the interval.** Change the room and rerun until the difference falls inside the
      estimator's confidence interval.
33. **Redo the pipeline in the measured room:** stems, levels, the arc. If the room is shorter, the
    strings should come back louder, which tests the owner's diagnosis.
    - *a.* **State the prediction first.** Write the predicted change (for example strings 3 dB louder) before
      the run, so the result can refute the diagnosis.
    - *b.* **Levels before notes.** Redo only the level fit in the new room first, keeping the notes, to
      isolate the room's effect on levels.
    - *c.* **Three rooms.** Plot the fitted string levels against RT for three rooms. A monotone fall with RT
      confirms that the room is buying sustain from the notes.
34. **Seating per band.** Violins left and cellos and basses right in a modern seating (or violins
    antiphonal): the inter-channel level difference per band locates each section, and the room
    transfer differs with the seat.
    - *a.* **Time differences.** Read the inter-channel time difference at onsets per band. At onsets it is
      less disturbed by reverberation than the level difference.
    - *b.* **Score-informed check.** Where the first violins' melody leads alone, the image should sit left;
      where the basses lead, right. The aligned score gives the frames.
    - *c.* **Period seating.** Many period ensembles seat violins antiphonally with basses left or centre.
      Test both seatings in pajupilli and keep the one that matches.
35. **Room-blind judging** (with 36): dereverberate the recording and the render with the same
    measured room before comparing, so the room can't buy points.
    - *a.* **Add rather than remove.** Instead of dereverberating, add the same long reverberation to both
      signals. Room differences drown while note errors remain.
    - *b.* **Judge direct frames only.** Restrict Zimtohrli to frames where the direct share (22–23) is high,
      without any inverse filter.
    - *c.* **Does the church still win?** Rerun the room choice under the room-blind judge. If the church
      still wins, its tail was not buying the points.

## B. The judge (36–65)

36. **Two judges.** Keep Zimtohrli on the full signal, and add a judge after the same measured-room
    inverse on both signals (35), where wrong notes can't hide in a tail.
    - *a.* **Pareto acceptance.** Accept a change only if neither judge worsens beyond its seed noise.
    - *b.* **A judge per stage.** Use the dry judge for note decisions and the full judge for levels and the
      room.
    - *c.* **Log the disagreements.** Keep a list of changes on which the judges disagree and give those to
      the owner's ear.
37. **An onset-weighted judge:** Zimtohrli on transient-emphasised signals (spectral flux), because
    Zimtohrli hardly minds timing (250 ms costs 0.0015).
    - *a.* **SuperFlux.** Use SuperFlux (Böck and Widmer 2013), a vibrato-robust onset function, and judge the
      difference between the onset functions.
    - *b.* **Measure the slope.** Shift one stem by 10, 30 and 100 ms and check that the judge rises steadily.
      A judge that does not see 30 ms is no timing judge.
    - *c.* **Ensemble lean.** The basses play ahead and the winds sit back. The onset judge should reward
      these per-family offsets, so test it with them in and out.
38. **A note-level F-measure** against a reference score aligned to the recording by DTW. Use it for
    validation only, never inside the transcription.
    - *a.* **Standard metrics.** Use mir_eval's note metrics with a 50 ms onset tolerance and an offset ratio
      of 0.2, so the numbers compare with published results.
    - *b.* **Instrument-aware F.** Count a note correct only with the right instrument, as in MT3's
      multi-instrument evaluation.
    - *c.* **Weight by role.** Report the melody, bass and inner voices separately. A missing melody note
      costs the listener more than a missing viola eighth.
39. **Mozart's own score (public domain) as validation truth.** Align K. 550 to the recording, and
    measure precision and recall of notes and instruments honestly.
    - *a.* **Which version.** K. 550 exists with and without clarinets. Decide which by the wind timbre at the
      wind entries before taking it as truth.
    - *b.* **A clean source.** Take the score from a public-domain edition, such as the old Breitkopf complete
      edition, not a modern copyrighted edition.
    - *c.* **Align by synthesis.** Render the true score with pajupilli and align by DTW on chroma between
      that render and the recording. This is more precise than aligning against a generic synthesizer.
40. **More takes with sequential tests.** Paired t-tests with early stopping: a candidate that is
    clearly worse after 4 takes needs no 12.
    - *a.* **Wald's SPRT.** Use a sequential probability ratio test with an indifference zone of, for example,
      0.0002 in Zimtohrli.
    - *b.* **Successive halving.** With many candidates, give each a few takes, drop the worse half and double
      the takes for the rest.
    - *c.* **A/A tests.** Run the procedure on two identical candidates to measure how often it declares a
      false winner.
41. **Antithetic takes:** seed pairs with opposite jitter, which lowers the variance of the paired
    difference.
    - *a.* **Control variates.** Use a cheap measure that tracks Zimtohrli (a band-energy distance) as a
      control variate on the paired differences.
    - *b.* **Common random numbers everywhere.** Share every seed between the two candidates, the room's and
      each seat's included (64).
    - *c.* **Measure the gain.** Over 20 takes compare the variance of paired differences with and without
      antithetic pairs. Keep the method only if it helps.
42. **Score per slice and accept local changes by their local slices.** That only works if a local
    edit doesn't re-roll the whole performance (43).
    - *a.* **Influence windows.** A note's slice is its own duration plus one RT after. Judge only that window
      for an edit to that note.
    - *b.* **Phrase slices.** Cut slices along the phrase: the violins' two-bar units from the upbeat, not
      fixed seconds.
    - *c.* **Check locality.** Edit one note and plot the change per slice. Slices far from the edit must
      change by less than the seed noise.
43. **Stable seeds per note in pajupilli.** Seed each note's and each seat's randomness from the
    note's identity (part, written time, key, seat), not from a running stream. Then one edited note
    changes only its own neighbourhood, and analysis-by-synthesis gets usable differences. This is
    the highest-leverage change for the judge.
    - *a.* **Through streamSeed.** Seed each note by `streamSeed(Stream::kPurpose, part, tick, key, seat)`
      with a new entry in `src/streams.h`, as the project's rules require.
    - *b.* **Chaos outlives seeds.** Bowed stick-slip is chaotic and sympathetic strings carry earlier notes,
      so equal seeds may still diverge. Measure how far an edit's effect spreads.
    - *c.* **A test.** Render twice with one note changed. Outside the note plus one RT the difference must
      stay below -60 dB.
44. **An analysis mode in pajupilli** with the stick-slip chaos damped (a deterministic bow), for
    fitting. Listening keeps the full chaos.
    - *a.* **Average instead.** Use the mean band power over 8 takes as the deterministic expectation, leaving
      pajupilli unchanged.
    - *b.* **A linear proxy.** Fit against an additive model per instrument built from pajupilli's partial
      tables, and only judge with the full model.
    - *c.* **Check the bias.** Damping the chaos removes noise and changes timbre. Verify that fitted levels
      move by less than 0.5 dB between modes.
45. **Fit in Zimtohrli's own domain** (rotator channels, its masking) so that the fit optimises what
    is judged.
    - *a.* **Use its spectrogram.** Call Zimtohrli's library to get its filterbank output and fit there,
      instead of rebuilding the domain.
    - *b.* **Its loudness, not its distance.** Fit on Zimtohrli's loudness picture with a plain squared error,
      which is easier to optimise than the full distance.
    - *c.* **Test the gain.** Compare the Zimtohrli reached by a fit in its domain with a fit in dB STFT. Keep
      the domain only if it wins beyond seed noise.
46. **A differentiable Zimtohrli proxy** in torch on the picture domain: loudness, masking and
    spreading. Levels are then fitted by gradients against what is judged.
    - *a.* **A learned proxy.** Train a small network to predict Zimtohrli from pairs of spectrograms gathered
      from the candidate history.
    - *b.* **Gradient-free instead.** Use SPSA, which needs two evaluations per step for any number of knobs,
      on the real Zimtohrli.
    - *c.* **Validate the proxy.** Require a rank correlation above 0.9 with Zimtohrli over 200 held-out
      candidate pairs before trusting its gradients.
47. **Masking-aware losses.** An error under a masker costs little (the one-sided fit started this).
    Take the masking from Zimtohrli's model.
    - *a.* **An established masking model.** Use the MPEG-1 psychoacoustic model's masking threshold as a
      cross-check of Zimtohrli's masking.
    - *b.* **Asymmetric costs.** Missing energy and extra energy are heard differently; give each its own
      masking weight and fit the two.
    - *c.* **Context matters.** Inner voices are masked in the forte but heard in the quiet opening. The
      weight must follow the context, not be fixed per instrument.
48. **Specific loudness (sones) as the domain:** Zwicker or Moore loudness per band. The owner's
    point that dB is what we hear and energy is what the sound sends, done properly: loudness adds
    neither as energy nor as dB.
    - *a.* **Time-varying loudness.** Use Glasberg and Moore's (2002) time-varying loudness, which handles
      short notes and the eighths' pulsing.
    - *b.* **ISO 532-1.** Zwicker's method from ISO 532-1 is standard and has reference implementations to
      check against.
    - *c.* **Partial loudness.** Use Moore's partial loudness of one instrument in the presence of the rest,
      which is what a listener follows in the mix.
49. **Several judges at once** (Zimtohrli, a multi-resolution STFT distance, a ViSQOL-like and a
    PEAQ-like measure), so as not to overfit one metric.
    - *a.* **Established measures.** Use PEAQ (ITU-R BS.1387) and ViSQOL v3 in audio mode as the extra judges.
    - *b.* **Rank aggregation.** Combine the judges by Borda count over candidates, which needs no scale
      matching.
    - *c.* **Check agreement.** Measure Kendall's tau among the judges over candidates. Low agreement shows
      which judge sees something the others miss.
50. **The owner's ear at checkpoints** (A/B with the change at 2 s). The ear outranks the metrics.
    - *a.* **Hidden reference.** Use a MUSHRA-like test with the recording as a hidden reference.
    - *b.* **One question per pair.** Each pair names the instrument, the change and the second it starts, so
      the answer is specific.
    - *c.* **Never block on it.** Collect the ear's checkpoints in batches and keep fixing meanwhile, as the
      owner prefers.
51. **A hold-out in time:** choose methods on 0–11 s and check them on 11–22 s.
    - *a.* **Folds.** Use 4 s folds and cross-validate over all of them, not one split.
    - *b.* **Musical hold-out.** Hold out the repeated phrase: choose methods on the first statement of the
      melody and test on its repetition.
    - *c.* **Report the gap.** Publish the train-minus-test gap with each method, as a direct measure of
      overfitting.
52. **A second recording of the same piece** by another orchestra, in another hall, with other
    tempi, for generality.
    - *a.* **Period instruments.** Choose a period-instrument recording at about A = 430 as the second one,
      which tests tuning and timbre at once.
    - *b.* **Tempo normalisation.** Align the two recordings by DTW so slices compare across different tempi.
    - *c.* **A pseudo-second recording.** Until a second recording is at hand, render the true score in
      another pajupilli room and treat it as a second take.
53. **Synthetic truth in the measured room:** pajupilli renders of known Classical scores, read back,
    with F-measures on notes, instruments and dynamics.
    - *a.* **With the chain.** Put the compressor and codec on the synthetic truth too, or the test is easier
      than the task.
    - *b.* **Other Classical scores.** Use other Haydn and Mozart symphonies, not only K. 550, so the method
      is not tuned to one texture.
    - *c.* **Check the domain gap.** Compare decay rates and level statistics between synthetic and real.
      Where they differ, synthetic F-measures mean less.
54. **Score sanity as a judge:** notes per beat, leaps in inner voices, notes out of range, impossible
    horn notes.
    - *a.* **Natural horns.** K. 550's horns are in B-flat alto and G. Natural horns play mostly the harmonic
      series, so other notes in their parts are suspect.
    - *b.* **A voice-leading model.** Score each part with a probabilistic model of Classical voice leading,
      trained on string quartets.
    - *c.* **Orchestration habits.** Cellos and basses usually double at the octave in this style; a bass part
      that leaves the cellos is suspect.
55. **Baselines:** MT3 and YourMT3+ transcriptions of the same recording, judged by Zimtohrli and by
    F-measure against the reference.
    - *a.* **Basic Pitch.** Add Spotify's Basic Pitch as a cheap pitch-only baseline.
    - *b.* **Render the baselines.** Render the baselines' MIDI with pajupilli and judge with Zimtohrli, so
      the judge is the same.
    - *c.* **Instruments or not.** Compare instrument-labelled baselines (MT3) with pitch-only ones to see
      what the labels are worth.
56. **Their notes as hypotheses:** feed the baselines' candidates into our fit.
    (2026-12-13: written up as the default path, a learned proposer in front and pajupilli as the judge: README,
    "Learned front ends, our forward model as the judge".)
    - *a.* **Weighted union.** Take the union of the baselines' notes with their confidences as priors in the
      fit.
    - *b.* **Only where residual is positive.** Add a baseline note only where our residual map (15) shows
      missing energy.
    - *c.* **Vote.** Accept a note where two baselines agree, and test the rest one by one.
57. **A timing judge:** the correlation of onset envelopes per band, because Zimtohrli is weak there.
    - *a.* **Lag per band and beat.** Cross-correlate onset envelopes per band and beat and report the lag,
      not only the correlation.
    - *b.* **DTW path.** Measure the DTW path's deviation from the diagonal as a timing error in ms.
    - *c.* **Musician's view.** A player hears a section ahead or behind; report the timing error per section,
      not per mix.
58. **A pitch-class judge:** chroma correlation per beat.
    - *a.* **CENS.** Use CENS chroma (smoothed, normalised), robust to timbre and dynamics.
    - *b.* **Bass chroma.** A separate chroma for the bass range below 200 Hz checks the harmonic root.
    - *c.* **Chord labels.** Label each beat's chord in G minor from both signals and count the agreement.
59. **The floor:** render the true score (39) with pajupilli and judge it against the recording. That
    score is the best reachable with perfect notes, so the gap between it and ours is the
    transcription's error and the rest is pajupilli's.
    - *a.* **Levels fitted too.** Fit levels on the true score as on ours, so the floor is not lowered by
      unfitted dynamics.
    - *b.* **Floor per slice.** Show the floor per time slice: where ours is close to it, stop; where far,
      work.
    - *c.* **The floor's own noise.** Report the floor's seed spread, so differences smaller than that are not
      read as transcription error.
60. **The floor split by family:** the true score with our strings and the true winds, and the
    converse. This shows where the transcription loses most.
    - *a.* **Factorial design.** Use a 2^k design over strings, winds, horns and basses, true or ours, to read
      main effects and interactions.
    - *b.* **Per instrument.** Go one level finer: true violas with all else ours.
    - *c.* **Interaction check.** If swapping strings and winds together gains more than the sum, the families
      mask each other.
61. **Leave-one-part-out sensitivity:** Zimtohrli with each part muted, on ours and on the true score.
    - *a.* **Shapley values.** Average each part's marginal contribution over orders of removal for a fair
      share.
    - *b.* **Scramble instead of mute.** Shift a part by one beat instead of muting it, to see the value of
      its timing apart from its energy.
    - *c.* **The violas.** Start with the violas: their eighths carry the opening, and a conductor would check
      them first.
62. **A surrogate model** (a Gaussian process) of Zimtohrli over the knobs, built from the history of
    candidates.
    - *a.* **Tree-based surrogates.** Use random forests or TPE, which cope with discrete knobs such as room
      choice.
    - *b.* **ARD kernels.** With automatic relevance determination the GP's length scales show which knobs
      matter.
    - *c.* **Test predictions.** Predict a few untried candidates and render them; the surrogate is kept only
      if it ranks them right.
63. **Bayesian optimisation** of global knobs (room, chain, section sizes, tuning, tempo) on noisy
    observations.
    - *a.* **Noisy expected improvement.** Use noisy expected improvement with batches, so several candidates
      render at once.
    - *b.* **CMA-ES.** Compare with CMA-ES, which needs no surrogate and copes with noise.
    - *c.* **Measure first.** Tuning (A = 459) and tempo come from measurement; take them out of the
      optimisation.
64. **Paired seeds inside the room** as well: the room's diffusion noise fixed across candidates.
    - *a.* **Deterministic diffusion.** Make the room's diffusion deterministic in analysis mode.
    - *b.* **Measure the room's share.** Measure the take-to-take spread caused by the room alone, by varying
      only its seed.
    - *c.* **Shared, not fixed.** Vary the room seed across takes but share it between the two candidates of
      each pair.
65. **Pool across seed sets** by meta-analysis: report each change with its pooled estimate and
    interval, not the best set.
    - *a.* **Random effects.** Use DerSimonian–Laird random-effects pooling, which allows the change's effect
      to differ between seed sets.
    - *b.* **Hierarchical Bayes.** Fit a hierarchical model over takes and seed sets and report the posterior
      of each change.
    - *c.* **Pre-registration.** Fix the seed sets and the decision rule before a run, so the reported result
      is not a chosen one.

## C. The front end: seeing the sound (66–100)

66. **A constant-Q or variable-Q transform** at 36 bins an octave, against the three-window STFT.
    - *a.* **Tune the bins to the recording.** Place the constant-Q bin centres on the semitones of A = 459
      (and on their thirds), so each note falls in a bin centre and the skirts carry no tuning bias.
    - *b.* **ERB spacing like the judge.** Use a variable-Q bank whose bandwidths follow the ERB scale, as
      Zimtohrli's own bank does, so what the analysis resolves is what the judge hears; the invertible
      nonstationary Gabor CQT (Holighaus et al.) also lets the fit resynthesise in that domain.
    - *c.* **Falsify cheaply.** Transcribe the 22 s with the three-window STFT and with the CQT, render both,
      and keep the CQT only if its Zimtohrli gain over paired takes is larger than the take-to-take spread.
67. **Reassigned spectrograms** (or synchrosqueezing) for the low notes: frequency precision without
    the 170 ms smear of an 8192 window. The C2 at 12 s was read 0.5 s late.
    - *a.* **Multitaper reassignment.** Average reassigned spectrograms over several Slepian tapers (Xiao and
      Flandrin) to cut the variance that reverberation adds to the reassigned points below C3.
    - *b.* **Parametric low end.** Below 150 Hz, fit a few damped sinusoids per 100 ms window by ESPRIT or
      MUSIC; with the basses' few partials there, a model order of 8 to 12 is enough and the onset error falls
      well under 170 ms.
    - *c.* **Test on a known C2.** Render a pajupilli cello and contrabass C2 in the church room with known
      onset times, and measure the onset error of the 8192 STFT, the reassigned spectrogram and
      synchrosqueezing; keep the method that times it within 30 ms.
68. **Pitch from long windows, time from short ones,** fused per note.
    - *a.* **Product of likelihoods.** Treat each window length as an expert giving a likelihood over (pitch,
      onset), and multiply them, so a 170 ms window decides pitch and a 10 ms one decides time without a hand
      rule.
    - *b.* **Pitch window placed after the attack.** A string player's pitch settles 50 to 100 ms after the
      bow starts; centre the long pitch window after the measured onset, not on it, so the attack's noise and
      glide do not bias it.
    - *c.* **One analysis, two resolutions.** Use a multiresolution bank (short windows at high frequencies,
      long at low) and read the time from the upper harmonics and the pitch from the lower ones of the same
      note.
69. **Time low notes by their upper harmonics.** A cello C2's 4th to 8th harmonics show its onset
    within 20 ms.
    - *a.* **Weighted median of harmonic onsets.** Take each harmonic's own onset time for harmonics 4 to 8
      and use the median weighted by each harmonic's rise in dB, so one masked harmonic cannot pull the time.
    - *b.* **Beyond the cellos.** Use the same timing for the bassoons and the horns' low notes, whose
      fundamentals in the church room are as smeared as the basses'.
    - *c.* **Calibrate the lag.** pajupilli's contrabass sounds early by the wave's length (26 ms at E1);
      measure in its stems how far the 6th harmonic's rise leads the fundamental's, and correct the reading by
      that lag.
70. **Phase-based onset functions** (phase deviation, complex domain) per band.
    - *a.* **Weighted phase deviation.** Use Dixon's weighted phase deviation and complex-domain functions
      ("Onset detection revisited", 2006), which weight each bin by its magnitude so the noisy room floor does
      not vote.
    - *b.* **Phase coherence across a comb.** A new note aligns the phases of its harmonics for a moment;
      score the coherence of phase advance across the comb of each candidate pitch instead of per band.
    - *c.* **A strong baseline first.** Compare against SuperFlux (Böck and Widmer 2013), a
      vibrato-suppressing spectral flux, on hand-marked onsets of the first eight bars; keep phase methods
      only if they win there.
71. **Instantaneous frequency per bin** reveals vibrato and section spread.
    - *a.* **An IF histogram per semitone.** Collect the instantaneous frequencies of all bins within ±50
      cents of each semitone; the histogram's width gives the section spread, its slow swing the vibrato.
    - *b.* **A family feature.** A solo flute or oboe gives a narrow IF line, a violin section a 10 to 20 cent
      wide one; feed the width into the instrument choice.
    - *c.* **Match the renders.** Measure the same IF spread on pajupilli's violin and viola section stems; if
      the renders are narrower than the recording, widen the section detuning in stringsect.cc rather than
      adding notes.
72. **Harmonic summation salience** per semitone (Klapuri), with iterative estimation and
    cancellation.
    - *a.* **A probabilistic version.** Use shift-invariant PLCA (Smaragdis) or a Bayesian harmonic model
      (Davy and Godsill) to get posterior salience rather than a hard peak pick.
    - *b.* **A key prior on candidates.** Weight the semitone candidates by their probability in G minor at
      that point, so a chromatic candidate needs more evidence than a scale degree.
    - *c.* **Check by the residual.** After the last cancellation the residual should sit at the room's
      diffuse floor; any band where it stays 6 dB above points to a missed note there.
73. **Spectral whitening** before multipitch estimation, so that timbre doesn't bias the pitch
    reading.
    - *a.* **Partial whitening.** Klapuri compresses the band magnitudes by an exponent of about 0.33 in ERB
      bands instead of flattening them fully; sweep the exponent from 0 to 1 and keep the best by Zimtohrli.
    - *b.* **Whiten by the room.** Divide by the church room's band response (its RT60 per band raises the low
      end) rather than by the timbre, so the room's colour is removed but the instruments' stays.
    - *c.* **Inversion: model the timbre.** Instead of erasing timbre, divide each candidate's comb by
      pajupilli's average spectral envelope for that family; the known timbre then helps the pitch rather than
      hiding it.
74. **Azimuth discrimination** (ADRess-style): separate the stereo mix by pan position per band.
    - *a.* **Soft azimuth masks.** Give each time-frequency cell a Gaussian posterior over pan position
      instead of a hard bin, which degrades gracefully in a hall where reverberation scatters the pan.
    - *b.* **Seating priors.** Use the usual seatings as priors: first violins left, cellos and violas right
      of centre in a modern layout, or second violins right in a period one; test which fits the recording.
    - *c.* **A one-number test.** Measure the level difference between channels in the violas' opening eighths
      and at the violins' upbeat; if they differ by less than 1 dB, azimuth will not separate these sections
      and can be dropped.
75. **DUET-style inter-channel phase and level clustering.**
    - *a.* **EM over (ILD, IPD).** Fit a Gaussian mixture to the cells' level and phase differences by EM,
      with one component per section and one wide component for the diffuse room.
    - *b.* **Only unaliased frequencies.** With spaced microphones the phase difference wraps above about 1 to
      1.5 kHz; cluster on phase only below that and on level only above.
    - *c.* **Use the first arrival only.** Reverberation blurs the clusters; take the cells from the first 30
      ms after each onset, where the direct sound leads, as the precedence effect does for a listener.
76. **Harmonic–percussive separation,** so that bow scratch and tonguing noise don't feed the pitch
    reading but do feed the onsets.
    - *a.* **Median-filter HPSS.** Use Fitzgerald's median filtering (2010) with a kernel of about 200 ms
      across time and 100 Hz across frequency, or Driedger's three-way split with a residual class for what is
      neither.
    - *b.* **Feed both sides.** Send the percussive layer to the onset reader and also compare it with the bow
      and breath noise in pajupilli's stems, so the judge sees the scratch on both sides.
    - *c.* **A musician's check.** Bow noise is strongest on forte down-bows at the frog; the percussive layer
      should jump at the forte tutti, and if it does not, the split is mixing up the room and the bow.
77. **The modulation spectrum per note:** a section's chorus, vibrato at 5–7 Hz, and the tremolo of
    the bow.
    - *a.* **A modulation filterbank.** Take gammatone envelopes and a modulation filterbank (Dau-style) from
      2 to 32 Hz per note, which separates slow swell, vibrato and fast bow tremolo in one picture.
    - *b.* **Beat-locked versus free modulation.** At a tempo near half note = 110, the violas' eighths fall
      at about 7 to 8 Hz, inside the vibrato band; tell them apart by phase-locking to the beat grid, since
      vibrato is not locked.
    - *c.* **Match to the renders.** Compare the modulation spectrum of each stem with the recording's and
      tune pajupilli's section vibrato rate and depth to fit, rather than reading the modulation as notes.
78. **Spectral envelope features** (cepstral) per note, for the family.
    - *a.* **A true envelope.** Use the cepstrally smoothed true envelope (Röbel) at each note's F0 instead of
      MFCCs, so harmonic spacing does not leak into the envelope at low pitches.
    - *b.* **Learned from pajupilli.** Train a small linear discriminant on the envelopes of pajupilli's
      flute, oboe, bassoon, horn and string stems, and classify each note's family by it.
    - *c.* **A listener's few features.** An ear tells oboe from flute by the strong 1 to 1.5 kHz formant and
      the flute's weak upper partials, and the clarinet by its weak even harmonics low down; three such
      features may beat 13 cepstral ones.
79. **A 5-cent log-frequency view** to measure the width of each partial: a section is a wide line, a
    solo wind a narrow one.
    - *a.* **Width against partial number.** Fit a Gaussian to each partial on the log axis; if the width in
      cents is constant across partials it is detuning in a section, if it grows it is inharmonicity or
      vibrato.
    - *b.* **Width over time.** Track the width through the 22 s; a section's spread often grows in the forte,
      which helps tell the tutti from a quiet solo line.
    - *c.* **Calibrate to player count.** Render one violin and pajupilli's section at 6, 10 and 14 players,
      measure the partial widths, and read the recording's section size from that curve.
80. **10 ms frames** for the fast passages.
    - *a.* **Adaptive frames.** Use 10 ms frames only where the onset density is high, such as the violins'
      eighth runs, and 23 ms elsewhere, to keep the frequency precision where speed does not matter.
    - *b.* **Fine hop, normal window.** Keep a 23 ms window but hop by 2.5 ms and interpolate the onset; the
      time precision then comes from the hop without losing bins.
    - *c.* **Ask the judge first.** Shift a render by 5 and 10 ms and measure Zimtohrli's change; if 5 ms
      costs nothing, 10 ms frames buy nothing for this judge.
81. **No weight above 14 kHz,** where the codec cut.
    - *a.* **Low-pass the renders too.** Filter the renders at the same 14 kHz cut before judging, so the
      judge does not count the renders' air band as an error the transcription cannot fix.
    - *b.* **A per-frame cutoff.** Lossy codecs move their cutoff with the bitrate; detect it per frame from
      where the spectrum drops 30 dB, and mask only above that.
    - *c.* **The low end too.** Treat below 30 Hz the same way: hall rumble and air handling there belong to
      no note and should carry no weight.
82. **Equal-loudness weighting** of the picture domain.
    - *a.* **Contours at the playing level.** Use ISO 226:2003 equal-loudness contours at about 70 to 80 phon,
      the level of a forte in the hall, instead of A-weighting, which fits only quiet sounds.
    - *b.* **The judge's own weighting.** Take the per-band weighting from Zimtohrli's filterbank and loudness
      stage, so the fit weights cells exactly as the judge will.
    - *c.* **Masking as weight.** Give a cell low weight when a louder partial within its critical band masks
      it; a partial masked in the forte tutti should not steer the fit.
83. **Itakura–Saito divergence** for power spectrograms. It is the maximum-likelihood measure for
    Gaussian complex sums with random phase (the owner's phases), and it is scale-invariant: quiet
    and loud regions count alike, a principled version of the dB losses.
    - *a.* **IS with a floor.** Add the room's noise floor (about 60 dB under the peak) to both sides before
      the IS divergence, since IS punishes near-zero model cells without limit.
    - *b.* **IS-NMF for the templates.** Fit the templates and activations by IS-NMF with multiplicative
      updates (Févotte, Bertin and Durrieu 2009), which suits the many quiet cells of a reverberant mix.
    - *c.* **Test on the room problem.** Refit the levels under IS and under the dB loss on held notes and
      compare how far each turns notes down to pay for the room's excess; IS should turn them down less if it
      is the better measure here.
84. **A sweep of β-divergences** (β = 0 IS, 1 KL, 2 Euclid) under Zimtohrli.
    - *a.* **Between the named values.** Music NMF often does best near β = 0.5 (Févotte and Idier 2011 study
      the whole range); sweep β in steps of 0.25 and pick by Zimtohrli on paired takes.
    - *b.* **β per region.** Allow a lower β in the quiet opening (violas and basses alone) and a higher one
      in the forte, or one β per stem, since the noise in the cells differs.
    - *c.* **β by likelihood.** β-divergences match Tweedie distributions; estimate β by maximum likelihood on
      the cell-wise differences between two takes of the same render.
85. **A Gamma likelihood per cell** with the shape set by the number of averaged frames.
    - *a.* **Effective degrees of freedom.** Set the Gamma shape from the effective number of independent
      frames under the window overlap (Welch's formula), not the raw frame count, which overstates confidence.
    - *b.* **Heavy tails.** Use a compound Gamma or a Student-t on log power, so a cough or a chair, a few
      cells far off, does not dominate the fit.
    - *c.* **Check the shape.** Histogram the ratio of two takes' power per cell; if it matches the Gamma of
      the chosen shape, the likelihood is right, if it is wider, lower the shape.
86. **The take variance per cell:** stems averaged over takes give a mean and a variance, and each
    cell is weighted by its inverse variance.
    - *a.* **Pooled variances.** With only a few takes the per-cell variance is noisy; pool it over
      neighbouring cells (±2 frames, ±1 bin) before weighting.
    - *b.* **Both sides' variance.** Add the recording's own uncertainty, estimated from the left-right
      difference in each cell, to the take variance.
    - *c.* **Bootstrap the weight.** Resample takes by bootstrap and check that the chosen note levels do not
      change by more than 1 dB; if they do, add takes rather than trust the weights.
87. **Partial tracking** (McAulay–Quatieri, SMS) joined into notes by continuity: events directly.
    - *a.* **Better linking.** Link peaks across frames by an HMM or Viterbi search (as in Depalle, Garcia and
      Rodet 1993) or by linear prediction of each partial's path (Lagrange and colleagues), not by nearest
      neighbour.
    - *b.* **Melody partials first.** Track only the 2nd to 6th partials of the violins' melody from the
      upbeat, which stand clear of the violas' eighths, and use the tracks as anchors for the rest.
    - *c.* **Cut the room's tail.** A partial continues in the reverberation; end the track where its decay
      turns to the room's slope (about 6 dB/s here) rather than at the last peak.
88. **Partials followed through vibrato** by their instantaneous frequency, not by fixed bands.
    - *a.* **Fan-chirp transform.** Use the fan-chirp transform (Weruaga and Képesi), which follows a linear
      pitch glide within a frame, to keep vibrato partials sharp.
    - *b.* **Warp by the F0.** Track F0 first and resample time so it is constant within each note, then read
      the partials in that warped frame.
    - *c.* **Is it needed here.** In a period-style performance the strings use little vibrato; measure first
      how far the partials move in the 22 s and skip this if it is under 10 cents.
89. **Common fate** (Bregman): partials sharing a vibrato and an onset belong to one note.
    - *a.* **Trajectory correlation.** Group partials whose log-frequency trajectories correlate above 0.8
      over 200 ms and whose onsets agree within 20 ms.
    - *b.* **Common amplitude too.** Bow pressure changes move all partials of a note together; add the
      correlation of their amplitude envelopes as a second cue.
    - *c.* **Weak fate means a section.** Players in a section do not vibrate in step, so their partials share
      fate only weakly; use the weakness as evidence for a section and strong fate for a solo wind.
90. **Harmonicity grouping:** partials at integer ratios to one F0.
    - *a.* **A harmonic sieve.** Use Duifhuis' harmonic sieve with a tolerance that grows with partial number,
      so slightly stretched partials still count.
    - *b.* **Pattern by family.** Allow the clarinet's weak even partials and the flute's weak upper ones as
      known patterns, so missing harmonics are not read as two notes; first check which version of K. 550,
      with or without clarinets, is playing.
    - *c.* **Score each grouping.** Compare a few groupings by how well a render of each matches the
      recording, rather than by a ratio threshold alone.
91. **Templates from the recording's exposed moments:** the opening's violas and basses alone give
    those sections' spectra in this room.
    - *a.* **The opening's three groups.** The first bar has the divided violas' eighths and the basses alone
      before the violins' upbeat; take the violas' and basses' templates there and the violins' from where
      they lead the melody.
    - *b.* **Winds from their entry.** The winds' first sustained chord sounds over a quieter string texture;
      take their templates from its middle after subtracting the strings' known templates.
    - *c.* **Inversion: the room from it.** Subtract a pajupilli render of the opening violas and basses from
      the recording; what remains there is the room and the template error, a clean measure of both.
92. **Template adaptation by EM,** starting from pajupilli's stems.
    - *a.* **MAP adaptation.** Adapt the templates by MAP with a prior weight, as in speaker adaptation, so a
      template moves only as far as the evidence warrants from pajupilli's stem.
    - *b.* **Adapt the synth, not the template.** Change a few pajupilli knobs (body filter, brightness) until
      its stems match the recording's templates, so the forward model improves along with the analysis.
    - *c.* **A smooth gain only.** Limit the adaptation to an 8-band gain curve per family, which captures the
      room and microphone colour and cannot turn a template into another instrument.
93. **A source-filter model per instrument:** a harmonic comb times a body filter fixed in frequency,
    shared over pitches (harmonic NMF).
    - *a.* **Source-filter NMF.** Use the source-filter NMF of Virtanen and Klapuri (2006) or Durrieu's
      excitation-filter model, with the filter shared over all pitches of one instrument.
    - *b.* **Filters from pajupilli.** Measure each instrument's body filter from pajupilli's stems over its
      range and fix it, so only the comb and gains are fitted.
    - *c.* **Known body resonances.** A violin's air mode lies near 275 Hz and its main wood modes near 450 to
      550 Hz, a viola's lower; place them as fixed anchors in the filter and let only their heights move.
94. **Several templates per pitch:** soft and loud timbre differ (Benetos and Dixon).
    - *a.* **One brightness parameter.** Interpolate between a soft and a loud template by one brightness
      value per note, which is smoother than picking among discrete templates.
    - *b.* **Templates from pajupilli's velocities.** Render each pitch at velocities 40, 80 and 120 and use
      those as the soft, middle and loud templates, matched to the forward model.
    - *c.* **Two are enough here.** The opening is piano and the tutti forte; two templates per pitch, p and
      f, may cover the 22 s, and a test with three shows whether the middle earns its place.
95. **Attack and sustain templates kept apart** (Benetos 2013 sound states: attack, sustain, decay).
    - *a.* **A room-tail state.** Add a release state whose spectrum is the room's tail of the note, so the
      reverberation is explained by the note and not by a new one.
    - *b.* **States in an HMM.** Tie the three templates to the states of the per-note HMM (126), so the order
      attack, sustain, decay is enforced.
    - *c.* **Test on the upbeat.** Check whether attack templates improve Zimtohrli on the violins' upbeat
      notes, where the attack is exposed; if not there, nowhere.
96. **A noise class for non-notes** (coughs, chairs, page turns), so they don't become notes.
    - *a.* **Flat, regularised templates.** Give the noise class broadband templates with smooth spectra and
      no harmonic structure, with a sparsity cost, so it only takes what no note can.
    - *b.* **Locate it.** Audience noise comes from another direction than the orchestra; use the
      inter-channel coherence and level of a cell to assign it to the noise class.
    - *c.* **First ask whether it is live.** If the recording is a studio take with no audience, the class has
      little to catch; listen to the quiet bars first.
97. **The recording's left and right channels both kept** in the picture as two observations,
    instead of their mean.
    - *a.* **Mid and side as observations.** Use M and S as the two observations, with S given a larger
      variance since it is mostly room.
    - *b.* **Per-section gains.** Fit each section's left and right gain jointly with the notes, so the pan
      becomes part of the model.
    - *c.* **Render in stereo.** Render pajupilli with an orchestral seating and judge left and right
      separately with Zimtohrli, so the stereo picture is tested too.
98. **The Zimtohrli rotator bank as the analysis bank** (the README's way-through item 3).
    - *a.* **The rotators' energies as features.** Use the energies of Zimtohrli's rotators per band and frame
      directly as the picture, so analysis and judge share frames and bands.
    - *b.* **A smooth approximation.** Build a differentiable approximation of the judge's front end for
      gradient fitting of note levels and times.
    - *c.* **Find the disagreement.** Map cells where the judge weighs heavily but the current front end
      resolves poorly; that shows where the front end misleads the fit.
99. **Read the tuning per band group** (strings against winds).
    - *a.* **Weighted partial deviations.** Estimate each group's tuning as the weighted mean deviation of its
      partials from the 12-tone grid, weights by partial level.
    - *b.* **Winds against strings.** Winds tune to the oboe's A, while strings may drift 2 to 5 cents sharp
      in the forte; read both and compare.
    - *c.* **Also over time.** Read the band groups' tuning per few-second slice, so drift (104) and group
      difference are not mixed up.
100. **The recording's own speed:** check whether the copy is resampled. Its A = 459 is close to
     A = 433 raised a semitone (458.7), and the `m`/`p` folders hold copies resampled by semitones.
     A resampled copy moves the body resonances too, and pajupilli's instruments then can't match
     them (101).
     - *a.* **Clues from hum and cutoff.** A copy resampled up a semitone moves mains hum from 50 to about 53
       Hz and the codec's cutoff by 6 %; look for hum lines and for a cutoff at an unusual frequency.
     - *b.* **The tempo as a clue.** Compare the tempo with known recordings of the same orchestra; a semitone
       resample also speeds the tempo by 6 %.
     - *c.* **Search the folders.** The `m`/`p` folders hold copies resampled by semitones; correlate this
       copy against them to see if it is one of their family.

## D. Tuning, pitch and spelling (101–115)

101. **Undo a resampling before analysis.** If the copy is a resampled one (100), resample it back
     so the instruments' formants sit where real ones do, and transcribe at the original pitch.
     - *a.* **High-quality resampling.** Resample by 2^(−1/12) with a high-quality filter (sox or
       libsamplerate) and compare Zimtohrli of the renders against both copies.
     - *b.* **Resample the renders instead.** Leave the recording as it is and resample pajupilli's renders
       up, which keeps the transcription's timing and avoids re-transcribing.
     - *c.* **A continuous factor.** Estimate the resampling factor continuously from the formants (102), not
       as a semitone; a tape speed error gives an arbitrary factor.
102. **Tell a resampled copy from a high pitch by the formants.** A real orchestra at A = 459 would
     still have its violins' body modes at their usual frequencies; a resampled copy has them
     raised. Compare the formant positions with pajupilli's.
     - *a.* **Violin body markers.** Use the violin's air mode near 275 Hz and its B1 modes near 450 to 550 Hz
       as markers; a resampled copy moves them by the same ratio as the pitch.
     - *b.* **Noise spectra.** Bow noise and breath noise have shapes that do not follow pitch; compare their
       spectral peaks with pajupilli's.
     - *c.* **The room as a marker.** A room's modes and reverberation do not move with the orchestra's pitch;
       their spectral pattern shifted by the resample ratio gives another test.
103. **Know the pitches in use.** Period orchestras play at A = 430, Vienna and Berlin at 443–445.
     459 is no orchestra's pitch, which is a strong hint of resampling.
     - *a.* **A prior over A.** Build a prior with modes at 415, 430, 440, 442 and 443 Hz, and compute the
       posterior over resampling factors given the measured 459.
     - *b.* **Recorded orchestras' pitch.** Some orchestras of the 1960s and 1970s played near 445 Hz; 459 is
       still 0.5 semitone above that, too far for a real pitch.
     - *c.* **Non-semitone speeds.** Tape and turntable speed errors give factors like 2 to 4 %, not
       semitones; test them too against the formants.
104. **Tuning drift over time:** an orchestra's pitch rises in a forte. Read the tuning per slice.
     - *a.* **A random-walk filter.** Smooth the per-slice tuning with a Kalman filter on a random walk with
       about 1 cent per second of process noise, so 1 s slices do not jitter.
     - *b.* **Per section and per family.** Read the drift separately for strings and winds; strings tend to
       creep sharp in the forte, while winds hold the oboe's pitch, and the gap between them is itself worth
       writing into the renders.
     - *c.* **A threshold test.** If the drift over the 22 s stays under 3 cents, use one A for the whole
       excerpt and spend the effort elsewhere.
105. **Octaves decided by the harmonic pattern:** the lowest real partial, and missing even
     harmonics for the clarinet.
     - *a.* **Subharmonic summation.** Use Hermes' subharmonic summation (1988), which adds compressed energy
       at the subharmonics of each partial, to choose between octave candidates by the whole partial pattern.
     - *b.* **Range limits.** A viola cannot sound below C3, a violin below G3, a flute below C4, a bassoon
       below B♭1; reject octave readings that put a family outside its range.
     - *c.* **The bass doubling.** The contrabass doubles the cellos an octave lower; decide whether the lower
       octave exists from the energy at 30 to 65 Hz against the room's floor there, not from the cello's
       pattern above.
106. **The contrabass written an octave higher than it sounds,** in the MusicXML (`<transpose>` with
     octave-change −1), checked against pajupilli's reader.
     - *a.* **A round-trip test.** Write one contrabass G2 with octave-change −1, read it with pajupilli's
       MusicXML reader, render it, and check that the F0 is G1.
     - *b.* **The Bassi staff.** Mozart wrote cellos and basses on one Bassi staff; consider writing them as
       one part that pajupilli splits with the octave doubling, which matches how the players read it.
     - *c.* **Inversion: sounding pitch.** Write the contrabass at sounding pitch with a bass clef and no
       transpose, and compare the render; if the reader mishandles `<transpose>`, this avoids it until it is
       fixed.
107. **Horns written transposed** (in B♭ alto and in G for K. 550) with `<transpose>`.
     - *a.* **Check both horns.** K. 550 has one horn in B♭ alto and one in G; write a known concert note for
       each, render, and measure the F0 so a sign error in the octave or the interval shows at once.
     - *b.* **Natural horn colour.** The written notes that need the hand in the bell on a natural horn are
       darker and softer; mark them, so pajupilli can play a stopped colour where a period player would.
     - *c.* **Inversion: concert pitch.** Write the horns in concert pitch for the forward model and keep a
       transposed copy only for printing; the render cannot then be wrong by a transposition.
108. **Clarinets in B♭ or A** when present.
     - *a.* **Detect the version.** K. 550 exists with and without clarinets; look for a voice with weak even
       harmonics in the 150 to 600 Hz range in the wind chords to decide which version is playing.
     - *b.* **Written with `<transpose>`.** If clarinets are present, write them in their transposed key with
       `<transpose>` (−2 for B♭, −3 for A) and check the round trip as for the horns (106).
     - *c.* **A cheap test.** Render the wind chords with and without clarinet parts and keep the version that
       Zimtohrli prefers by more than the take spread.
109. **The key read** (Krumhansl–Schmuckler) per phrase, with modulations.
     - *a.* **Other profiles.** Krumhansl–Schmuckler profiles favour major keys; Temperley's or Aarden's
       profiles and an HMM over keys follow modulations more steadily.
     - *b.* **What the 22 s holds.** The opening stays in G minor and moves to the dominant D; a detector that
       finds any other key here is wrong, which makes a cheap test.
     - *c.* **The key as a prior.** Feed the key back as a prior on pitch candidates (72), so an F♯ is
       expected as a leading tone and an F natural needs more evidence.
110. **Spelling in the key:** E♭ and F♯ in G minor, not D♯ and G♭.
     - *a.* **A known algorithm.** Use Meredith's ps13 pitch-spelling algorithm, or Cambouropoulos' method,
       both of which spell by the surrounding tonal context.
     - *b.* **By direction.** In passing chromatic notes, spell rising lines with sharps and falling lines
       with flats, as Mozart did; a C♯ rising to D and a D♭ falling to C.
     - *c.* **The render does not care.** pajupilli ignores spelling; check that a spelling change leaves the
       render bit-identical, so spelling can be tuned for readers without touching the fit.
111. **Clefs:** the alto clef for the violas, bass and tenor for the cellos.
     - *a.* **By tessitura.** Switch the cellos to tenor clef only when they stay above D4 for two bars or
       more, and back when they fall.
     - *b.* **The autograph's choice.** Follow Mozart's clefs: alto for the violas and bass for the Bassi; the
       cellos and basses share the staff, so tenor clef does not arise here.
     - *c.* **A reader test.** Open the output in MuseScore and check that every part shows the right clef and
       no ledger-line ladders over three lines.
112. **Expressive intonation recognised as such:** high leading tones and just thirds in wind chords
     are no reason for another note.
     - *a.* **A tolerance band.** Allow ±30 cents around the expected scale degree before a second pitch is
       considered, and widen it to ±40 cents for held wind chords.
     - *b.* **Measure what the players do.** Read how far the F♯ leading tones sit high (often 5 to 15 cents)
       and how far the major thirds in wind chords sit low (toward just, −14 cents) in this recording.
     - *c.* **Play it back.** Let pajupilli render the same expressive intonation, so the judge does not count
       the players' tuning as an error of the transcription.
113. **The same pitch class across a section's spread:** a section's detuning spread (±5–10 cents) is
     not two notes.
     - *a.* **A mixture with a minimum gap.** Cluster each partial's spread in log-frequency with a Gaussian
       mixture whose components must lie at least 50 cents apart, so a section's detuning always stays one
       component.
     - *b.* **Spread measured per section.** Measure each section's spread on its exposed notes, such as the
       violins' held D in the opening melody, and use that width as the expected shape of one note from that
       section.
     - *c.* **Real divisi.** The opening violas are divided and play two different notes; a gap of a third or
       more is two notes, and the merge rule must never cross that.
114. **Vibrato extent** is not a trill: a trill alternates two stable pitches at 8–14 Hz.
     - *a.* **A threshold.** A pitch excursion over 70 cents with flat plateaus at both ends is a trill; a
       smooth swing under 50 cents is vibrato.
     - *b.* **The shape.** Vibrato is nearly sinusoidal at 5 to 7 Hz; a trill has square-like steps; compare
       the fit of a sine and a square to the pitch track.
     - *c.* **Practice.** A Classical trill starts on the upper note and ends with a turn; an upper-note start
       found in the track supports a trill reading.
115. **Write the real A4** (`<sound>`, text) and give pajupilli an `-a4` option. The tempo-scaling
     trick (`tscale`) then goes.
     - *a.* **The option.** Implement `-a4` in pajupilli's MusicXML reading, so a part's notes are tuned to
       the given A, and remove tscale.
     - *b.* **Per-part cents.** Instead of one A, write a cents offset per part, which also carries the
       strings' and winds' different tuning (99).
     - *c.* **Test it.** Render with `-a4 459` and with tscale and compare Zimtohrli and the note timing;
       tscale also stretches the attacks, which `-a4` does not.

## E. Notes as events: starts and ends (116–150)

116. **Notes as events** (a start, an envelope, an end) instead of free frames: the README's first
     "next" step.
     - *a.* **A parametric envelope.** Fit each note's envelope as attack, decay, sustain and release plus the
       room's tail by Gauss–Newton, with five or six parameters per note.
     - *b.* **Convolutive NMF.** Use convolutive NMF (Smaragdis 2004) with time-frequency event templates, so
       a note is one activation with a shape rather than a run of frames.
     - *c.* **A bow stroke.** Treat a string note as a bow stroke with speed, pressure and a start, the
       quantities pajupilli already plays, and fit those.
117. **Onset evidence summed over a note's harmonic comb.** A new note raises many harmonics at
     once, a crescendo raises them smoothly.
     - *a.* **Normalised comb flux.** Sum the positive log-flux over the comb's bins and divide by the number
       of bins, so high notes with few bins below 14 kHz are not favoured.
     - *b.* **Phase over the comb.** Add the phase coherence across the comb's harmonics, which jumps at a new
       note and stays flat in a crescendo.
     - *c.* **Test on the forte.** The crescendo into the forte tutti must give no false onsets; count them
       there.
118. **Low notes timed by their high harmonics** (69). This would have found the C2 at 11.95 s.
     - *a.* **Cross-correlation.** Cross-correlate the envelope of the high harmonics with that of the
       fundamental and use the lag to shift the low note's onset.
     - *b.* **Other instruments.** Apply it to the bassoons' and horns' low notes too.
     - *c.* **Validate.** The method must place the C2 at 11.95 s within 30 ms; use it as the first test.
119. **Bow changes are dips, not onsets.** Classify them.
     - *a.* **A classifier.** A dip of 3 to 10 dB lasting under 60 ms, with no pitch change and no phase reset
       across the comb, is a bow change.
     - *b.* **Write the bowing.** Write the bow changes as slur boundaries, so the score carries the bowing.
     - *c.* **Render them.** Check that pajupilli's planned bowings put the bow changes in the same places, so
       the judge does not see dips the render lacks.
120. **Repeated notes from amplitude modulation at the beat's subdivision:** the violas' eighths in
     the opening.
     - *a.* **A beat-locked comb.** Filter the envelope with a comb at the eighth-note rate locked to the beat
       grid, and read each eighth's onset from its phase.
     - *b.* **A matched filter.** Use pajupilli's render of the violas' opening eighths as a template and
       correlate it with the recording.
     - *c.* **Detached eighths.** Classical violas play such eighths detached with a small gap; expect a dip
       of a few dB between them, not a clean silence.
121. **Top-down onsets.** Propose notes at the beat grid's subdivisions and verify the evidence there.
     - *a.* **A grid test.** Propose notes at every 16th of the beat grid and test each with a likelihood
       ratio against "no new note".
     - *b.* **A Bayesian grid.** Put a prior on onsets that favours the grid but allows off-grid starts.
     - *c.* **A score check.** Compare the found notes with the published score of K. 550 as a falsification
       test, not as an input.
122. **Ends from the room model** (18).
     - *a.* **A two-slope fit.** Fit each note's release with two slopes, the note's own decay and the room's,
       and put the end at their knee; the knee is better defined than a level threshold in a 4 s room.
     - *b.* **Ends from the next note.** In legato and detached strings, a note usually ends where the same
       player's next note starts; use the next onset in the same part as the strong prior and the room model
       only for the last notes before a rest.
     - *c.* **Test where the room is bare.** The rests after the forte chords leave only the room; there the
       ends read from the room model must agree with the recording's knee to within 50 ms, or the room model
       is off, not the ends.
123. **Legato against detached** from the overlap of envelopes.
     - *a.* **The depth of the dip.** Measure the envelope minimum between successive notes relative to the
       smaller peak; a dip under 3 dB with a pitch change is legato, one over 10 dB is detached.
     - *b.* **Classical default.** Classical strings play detached unless a slur is written, and Mozart slurs
       the melody's sighs in pairs; use that as a prior and let the dip only overrule it with clear evidence.
     - *c.* **Write slurs and check them.** Write the legato found as `<slur>` and render both readings of an
       unsure pair; the one Zimtohrli prefers decides it.
124. **Duration priors per instrument and style:** winds hold chords, strings play detached eighths.
     - *a.* **Log-normal priors in beats.** Fit a log-normal duration prior per family and role, in beats not
       seconds, so the prior holds when the tempo changes.
     - *b.* **Learn from scores.** Measure durations in the strings test scores in /home/jyrki/midi/strings
       and in a few Classical symphonies, per family, as the prior's source.
     - *c.* **Shorter than written.** Classical players hold notes 70 to 90 % of their written value, and the
       room fills the rest; a prior on the sounding fraction keeps written values from being read too short.
125. **Offsets read per instrument.** The flutes were read too short (×1.6 helped). Fix the reader's
     end threshold per family instead of scaling afterwards.
     - *a.* **A threshold relative to the tail.** Set the end where the note's level falls below the room tail
       it has excited, about 6 dB above the tail's level, instead of a fixed level under the peak.
     - *b.* **Learn the thresholds from stems.** pajupilli's stems have known ends; tune each family's
       threshold until the reader finds the stems' ends within 30 ms, then apply it to the recording.
     - *c.* **Families decay differently.** A flute note stops when the breath stops, a string note rings on
       its open strings and body; give strings a lower threshold and flutes a higher one, and check that the
       ×1.6 scale is no longer needed.
126. **HMMs per note** with attack, sustain and release states (Benetos 2013).
     - *a.* **Per-note HMM smoothing.** Use a two-state on/off HMM per pitch over frame-wise salience, as
       Poliner and Ellis (2007) did over classifier outputs, before adding the attack and release states.
     - *b.* **A room-tail state.** Add a fourth state after release whose spectrum is the room's decay of the
       note, so the tail is not read as a held note.
     - *c.* **Inversion: a single sustain state.** Test a one-state-per-note model against the three-state
       one; if the extra states do not raise Zimtohrli, keep the simple one.
127. **Explicit-duration HMMs** (Benetos, Weyde).
     - *a.* **Durations in beats.** Give the duration distributions in beats via the beat grid, so the model
       favours eighths, quarters and halves rather than arbitrary lengths.
     - *b.* **Gamma durations.** Use a hidden semi-Markov model with Gamma duration distributions per state,
       which matches the near-fixed attack length better than the geometric tail of a plain HMM.
     - *c.* **A minimum duration.** The cheapest version is a minimum duration of about 40 ms for any note,
       which removes most spurious short notes at a fraction of the cost.
128. **Bayesian online change-point detection** per band group.
     - *a.* **Three band groups.** Run Bayesian online change-point detection (Adams and MacKay 2007) on the
       low (under 250 Hz), mid (250 Hz to 2 kHz) and high band groups separately, and join their change
       points.
     - *b.* **A hazard tied to the beat.** Make the change-point hazard rate rise near the beat grid's
       subdivisions, so a change is more readily accepted where notes usually start.
     - *c.* **A simple baseline.** Compare with a CUSUM detector on each band group's log energy; if CUSUM
       finds the same changes within 20 ms, use the cheaper one.
129. **Onset spread in a section** (20–50 ms between players) as a distribution. Its width also hints
     at the section's size.
     - *a.* **A mixture over players.** Model a section onset as the arrival of several players, each with its
       own small delay, and fit the mean and width from the rise's shape.
     - *b.* **Set the render's spread.** Feed the measured width back into pajupilli's string section timing
       spread, so the render's attacks smear as the recording's do.
     - *c.* **Width tells the size.** A section of 6 players gives a narrower spread than one of 14; calibrate
       the relation on pajupilli renders with known player counts.
130. **A crescendo is not a new note:** a new note resets the partials' phases and shows flux in the
     high harmonics.
     - *a.* **A phase reset test.** Predict each partial's phase from its instantaneous frequency and compare
       it with the observed one; a jump across many partials at once is a new note, smooth growth is a
       crescendo.
     - *b.* **High-harmonic flux.** A crescendo brightens the sound gradually, a new note raises the high
       harmonics in one step; compare the slope of the energy above the 6th harmonic over 30 ms.
     - *c.* **Read only the direct part.** Reverberation keeps old phases alive, so run the test only on the
       first 30 ms after each candidate onset, where the direct sound dominates.
131. **Vibrato starting** marks a long note's middle, not a new note.
     - *a.* **Detect the FM's start.** Detect when a 5 to 7 Hz frequency modulation appears in a held note's
       partials, and mark that point as inside a note, not a new one.
     - *b.* **Use pajupilli's growth.** pajupilli already grows vibrato on long notes; use its vibrato start
       times as the expected place where the recording's vibrato starts.
     - *c.* **Period practice.** In a period-style performance vibrato is sparse and used as an ornament on
       long notes; its start then marks an expressive point, not a note boundary.
132. **Appoggiaturas** (Mozart's sighs): 50–150 ms notes stepping into a longer one.
     - *a.* **The sigh motif.** The opening melody is built on falling semitone pairs, E♭ to D; check whether
       the first note of each pair is played as an appoggiatura, longer and stressed, and write it so.
     - *b.* **Grace or written note.** Write the short note once as a `<grace>` and once as a full note,
       render both, and let Zimtohrli decide.
     - *c.* **Duration tolerance.** Accept 50 to 150 ms notes as appoggiaturas only when they step to a longer
       note by a second; other short notes are passing notes.
133. **Trills:** two pitches alternating at 8–14 Hz, written as `<trill-mark>`.
     - *a.* **Alternating salience.** Detect a trill as two pitch saliences a step apart that alternate at 8
       to 14 Hz.
     - *b.* **Start on the upper note.** A Classical trill begins on the upper note; use that to tell which of
       the two is the written note.
     - *c.* **Check the reader.** Write a trill with `<trill-mark>`, render it with pajupilli and measure the
       rate; if the reader does not play it, fix the reader before writing trills.
134. **Turns and mordents,** written as ornaments.
     - *a.* **Contour templates.** Match the pitch contour against templates of a turn and a mordent at the
       measured tempo.
     - *b.* **Use pajupilli's ornaments.** pajupilli's director adds ornaments (PJ_ORNAMENTS); compare the
       recording's ornaments with what the director chooses.
     - *c.* **Rare in these bars.** The 22 s of the opening hold few if any turns; make this low priority and
       use it as a false-positive check.
135. **Bowed tremolo:** fast amplitude modulation on one pitch, written as `<tremolo>`.
     - *a.* **The modulation rate.** Bowed tremolo shows unmeasured amplitude modulation at 12 to 20 Hz on one
       pitch, faster than measured sixteenths.
     - *b.* **Locked or free.** Measured repeated notes lock to the beat grid, unmeasured tremolo does not;
       test the phase-locking to tell them apart.
     - *c.* **Render test.** Write the tremolo with `<tremolo>`, render it, and check the result against the
       recording's modulation spectrum (77).
136. **Pizzicato:** string-range notes with a free decay and no sustain, written "pizz.".
     - *a.* **A decay fit.** Fit an exponential decay with no sustain to each candidate; a pizzicato note
       decays with a T60 under a second from its own string, before the room's tail.
     - *b.* **A pizzicato template.** Use pajupilli's pizzicato stems as templates for the shape of the attack
       and decay.
     - *c.* **A false-positive test.** The opening bars have no pizzicato; any pizzicato found there is a
       false positive and a measure of the detector's error.
137. **Staccato:** a note shorter than half its inter-onset interval.
     - *a.* **A soft ratio.** Instead of a hard cut at half the inter-onset interval, give each note a
       staccato probability that rises from 0.3 to 0.6 of the interval, and write a dot only above 0.8
       probability.
     - *b.* **Measure under the room.** The 4 s room makes every note look longer; read the sounding length
       from the direct sound's fall (the first knee, 122), not from where the level meets a threshold.
     - *c.* **Dots or wedges.** Classical scores use both; a very short and strongly attacked note reads as a
       wedge, a short and light one as a dot, and the forte's repeated chords are the place to test the
       difference.
138. **Accents and sforzandi:** an onset peak over the following sustain.
     - *a.* **Peak over sustain.** A peak over 4 dB above the following sustain within 100 ms is an accent.
     - *b.* **The forte's sforzandi.** Mozart writes sforzandi in the forte; check that each found one is in
       the forte and marks the beat.
     - *c.* **Velocity split.** pajupilli splits velocity into attack and body (PJ_VELBODY); write the accent
       so the attack is louder, not the whole note.
139. **fp, sf and hairpins** from the envelope's slopes over phrases.
     - *a.* **Piecewise linear fit.** Fit the level in dB over each phrase with a few linear pieces; a slope
       over 3 dB/s over a second is a hairpin.
     - *b.* **Write wedges.** Write the hairpins as `<wedge>`, and the fp as a dynamic mark.
     - *c.* **Relative marks.** Dynamics are relative to the context; write marks by their place in the
       phrase, not by an absolute level.
140. **Fermatas:** long holds at phrase ends with the tempo stopped.
     - *a.* **Tempo tracking.** Detect fermatas as places where the beat tracker's tempo drops by more than
       half over one beat while a note or chord holds.
     - *b.* **None in these bars.** The 22 s of the opening hold no fermata; anything found there is a false
       positive and measures the detector's error rate.
     - *c.* **A falsification test.** Render the excerpt with one chord held twice as long and check that the
       detector finds it and nothing else.
141. **Chords released together** in a section: one release time per chord.
     - *a.* **One release per chord.** Fit a single release time per chord and section, with each part allowed
       a small offset of ±20 ms, instead of independent ends per note.
     - *b.* **Winds and strings differ.** Wind players stop together on the breath; string players release
       with the bow, a little less together; give the winds a narrower offset prior.
     - *c.* **The conductor's cutoff.** A conductor's cutoff ends a held chord for all parts at once; where a
       whole-orchestra chord ends, tie all its notes' ends to one time.
142. **Compensate the forward model's latency.** The render measures 80–180 ms late, so measure
     pajupilli's onset latency per instrument, key and velocity from the stems, and write each
     onset that much earlier.
     - *a.* **Measure with clicks.** Render single notes of each instrument at a grid of keys and velocities
       from a known MIDI time and find the onset in the stem, which gives a latency table.
     - *b.* **pajupilli tells it.** Have pajupilli write each note's planned sounding time (after its
       playing-ahead and its attack) into a side file, so nuotintaja need not measure it.
     - *c.* **Velocity dependence.** Soft notes speak later than loud ones in bowed and blown instruments; fit
       latency as a function of velocity and pitch per instrument, not a single number.
143. **Attack transients** (the first 100 ms) as their own templates.
     - *a.* **Deconvolution NMF.** Use NMF deconvolution (NMFD) with 100 ms attack templates, so each attack
       is one activation in time and its shape is learned.
     - *b.* **Per family.** Bow attacks, tongued wind attacks and horn attacks differ in noise and length;
       keep one attack template per family at least.
     - *c.* **Test by the judge.** Check whether attack templates raise Zimtohrli on the violins' upbeat and
       the forte chords; if not, they add parameters without benefit.
144. **Winds' tonguing onsets** in the time domain, from high-passed envelopes.
     - *a.* **A high-passed envelope.** Take the envelope above 4 kHz, where the tonguing's noise burst stands
       out, and find the onset by its derivative.
     - *b.* **Flute and oboe differ.** A flute's tonguing is a soft breathy burst, an oboe's a sharp click;
       use two templates.
     - *c.* **Slurred notes have none.** Wind notes under a slur start without tonguing; a missing burst with
       a pitch change suggests a slur.
145. **The near channel's onset is earlier:** use the first arrival.
     - *a.* **Per-onset cross-correlation.** For each onset, cross-correlate the left and right channels'
       high-passed envelopes over ±5 ms and take the earlier one's time.
     - *b.* **The first arrival.** Use the first arrival as the onset, as the precedence effect does for a
       listener.
     - *c.* **Seating as a prior.** Knowing the seating, the violins arrive first on the left and the basses
       on the right; use that to check the measured lead.
146. **A strong-beat prior:** onsets are more likely on beats.
     - *a.* **Metrical weights from data.** Weight onset candidates by metrical level (bar, half bar, quarter,
       eighth, sixteenth), with the weights learned from the onset counts in Classical symphony scores at the
       same metre.
     - *b.* **A probabilistic meter.** Use a bar-pointer model (Whiteley, Cemgil and Godsill) that infers beat
       and bar position jointly with the onsets, so the prior follows the music instead of a fixed grid.
     - *c.* **The upbeat is the test.** The violins' melody starts on an upbeat before the first full bar; a
       prior that pushes those first E♭ and D notes onto the downbeat is too strong, which makes a quick check
       of its weight.
147. **Tutti attacks share one onset** with small per-part offsets.
     - *a.* **A shared onset with offsets.** Model a tutti attack as one shared onset plus per-part offsets
       with a Gaussian prior of about 20 ms width, fitted jointly.
     - *b.* **One time per family.** Winds and horns often speak 10 to 30 ms after the strings in a hall; let
       each family's offset have its own mean, fitted once for the excerpt.
     - *c.* **The conductor's beat.** In a conducted orchestra the tutti chords follow the downbeat; check
       that the forte's tutti attacks found in the recording fall within 40 ms of each other, or the per-part
       onsets are wrong.
148. **Silence detection:** general pauses as anchors for the room and the meter.
     - *a.* **Pauses by the room's slope.** Find frames where every band falls at the room's own decay rate
       (about 6 dB/s here) and no band rises; these are pauses or the ends of held chords.
     - *b.* **Measure the room there.** Each pause gives a clean reading of the room's decay per band, which
       can replace the church room's assumed RT60 in the fit and answer the 25 dB/s against 1 dB/s question.
     - *c.* **Short breaths too.** Even without a general pause, the short breaths between the opening's
       phrases leave 100 to 200 ms of room alone in the upper bands; use them as small anchors for the room
       and the bar lines.
149. **Note-count self-consistency:** the number of notes found per beat against texture expectations.
     - *a.* **Expected polyphony per section.** Each wind plays one note at a time, the divided violas two,
       the violins one or two in octaves; flag any beat where a part holds more notes than it can.
     - *b.* **A score check.** Compare notes per beat with the published score of K. 550 in the same bars; a
       ratio over 1.3 points to doubled or room-made notes.
     - *c.* **Texture follows the dynamics.** A sudden rise in notes per beat without a rise in level is
       suspect; in the forte the count rises with the level, in the piano opening it should stay at four to
       six notes per beat.
150. **Uncertain onsets carried as distributions** into the fit, not fixed early.
     - *a.* **Weighted samples.** Carry each uncertain onset as a few weighted samples (from the onset
       function's peak shape) and let the level fit choose among them by Zimtohrli.
     - *b.* **Marginalise in the fit.** Compute the expected model spectrogram over each onset's distribution,
       which blurs the attack by the uncertainty instead of committing to one time.
     - *c.* **A Gaussian and a refinement.** Approximate each onset as a Gaussian with a mean and a width, fit
       the levels first, then refine the onsets with the widths as priors; the fit and the times then improve
       together.

## F. The mathematician's inverse (151–200)

151. **State the problem:** y = C(R(A(s))) + n, where s is the score, A pajupilli, R the room, C the
     chain and n the noise. Seek the maximum of p(s | y) ∝ p(y | s) p(s), with p(s) a music language
     model.
     - *a.* **Sample the posterior, not only its peak.** Keep a set of K likely scores weighted by p(s | y)
       instead of one MAP. Notes present in all of them are written plainly; notes present in some are flagged
       as uncertain for the owner to hear.
     - *b.* **Score and performance as two latents.** Split s into the written notes and the performance
       (tempo curve, dynamics, onsets per player). Each gets its own prior: harmony and voice leading for the
       notes, a conductor's smooth tempo and level habits for the performance.
     - *c.* **An oracle upper bound from the published score.** Render the published K. 550 opening through
       the same A, R and C and compute its p(y | s). If the transcription scores better than the real score,
       the likelihood is rewarding room mismatch, not notes.
152. **Mixed discrete and continuous search:** discrete moves (birth, death, split, merge, shift,
     octave, instrument swap) alternated with continuous fits of level and time.
     - *a.* **Moves a copyist would make.** Add discrete moves that act on musical units: copy a bar from
       violin I to the flute an octave up, repeat the previous bar, tie two notes, fill a bar with the violas'
       repeated eighths. One move then changes several notes coherently.
     - *b.* **Matching-pursuit ordering.** Score every candidate discrete move by the gain after a quick
       continuous refit of its neighbours, accept only the best per round. This is orthogonal matching pursuit
       with music-shaped atoms.
     - *c.* **Beam search per bar.** Keep the best B = 8 note sets per bar, extend bar by bar, and prune with
       a lower bound from the NNLS fit of 166. The discrete search becomes bounded and repeatable.
153. **Reversible-jump MCMC** over note sets, with the stem surrogate as the fast likelihood and
     periodic full renders as checks.
     - *a.* **Data-driven proposals.** Draw birth proposals from peaks of the current residual spectrogram and
       death proposals from notes with low gain, as in data-driven MCMC (Tu and Zhu, 2002). Acceptance rates
       rise far above blind proposals.
     - *b.* **Delayed acceptance.** Use the stem surrogate as a first-stage accept and a full render as the
       second stage (delayed-acceptance MCMC, Christen and Fox, 2005). The chain stays exact for the full
       model while most proposals die cheaply.
     - *c.* **A synthetic truth test.** Run the chain on a pajupilli render of a known MusicXML of the opening
       in the church room. Note F1 against chain length tells whether RJMCMC is worth its cost before it meets
       the real recording.
154. **Simulated annealing** on the note set with the surrogate.
     - *a.* **Parallel tempering.** Run four chains at temperatures 1, 2, 4, 8 and swap states between
       neighbours. This escapes local minima such as an octave-wrong bass line better than one cooling
       schedule.
     - *b.* **Temperature in Zimtohrli units.** Set the start temperature so that a move costing as much as a
       1 dB level error is accepted half the time, and cool until it is accepted 1 % of the time. The schedule
       then means something perceptual.
     - *c.* **Anneal the rhythmic grid.** Let the temperature be the grid: half notes first, then quarters,
       then eighths, then sixteenths. Coarse structure (the bass line, the wind chords) settles before the
       violas' eighths are placed.
155. **Learn the non-additivity.** The stems explain only 48–65 % of their own full render: learn a
     context correction (section sharing, divisi, joins) as a small model.
     - *a.* **A second-order expansion instead of a learned model.** Render the pairs that share a section or
       a register (violin I + II, violas divisi, cello + bass) and tabulate the pair term per band. The full
       render is predicted as stems plus pair corrections.
     - *b.* **Leave-one-out stems.** Define each part's stem as the full render minus the full render without
       that part. The context (section sharing, joins, room) is then inside the stem, and the stems sum to the
       full render by construction up to chaos.
     - *c.* **Fix it at the source.** Find what in pajupilli breaks additivity (shared section players in
       src/stringsect.cc, a common room send, joins) and offer a stem mode that renders a part with its
       context but outputs only its own players.
156. **Model divisi explicitly:** a section playing two notes gives each half its players (−3 dB),
     which explains the violins' −6.6 dB in context.
     - *a.* **Check which part is divided.** In the K. 550 opening the divided part is the violas'
       accompaniment, not the violins. Render violin I alone and with violin II and the violas to see where
       the −6.6 dB really comes from before adding a divisi rule.
     - *b.* **Continuous player count.** Fit a player count per part and bar, with level 10·log10(n) and
       chorus width growing with n. Divisi is then a halving of n, found by the fit instead of assumed.
     - *c.* **Divisi by timbre.** Half a section has fewer detuned copies, so its partials are narrower and
       its amplitude beating slower. Use the line width of 206 to detect divisi independently of the level.
157. **Jensen done right:** fit in the log domain with E[log|Σ|²] under Rayleigh statistics, so that
     energy and dB agree with random phases.
     - *a.* **Monte Carlo instead of Rayleigh.** Average the log spectra of the K takes directly. The takes
       are samples of the phases, so E[log] needs no distribution assumption, and it holds where one note
       dominates.
     - *b.* **Rician cells.** A cell with one strong direct partial plus a diffuse tail is Rician, not
       Rayleigh. Use the K-factor (direct over diffuse power) per cell from the stems, which changes the
       log-domain bias from 2.5 dB toward 0 dB.
     - *c.* **Test for the 2.5 dB offset.** Under Rayleigh statistics the mean of 10·log10 power lies 2.5 dB
       under 10·log10 of the mean power (Euler's γ times 10/ln 10). Look for a uniform level offset of that
       size between the energy and dB fits now.
158. **An exponential or Gamma likelihood per cell,** the statistics of the power of random-phase
     sums.
     - *a.* **Shape from the data.** Use a Gamma with shape k equal to the number of independent bins and
       frames pooled in a cell. Estimate k from the recording's variance in steady sustained chords, where the
       true power is nearly constant.
     - *b.* **Itakura-Saito NMF.** The exponential likelihood's negative log is the Itakura-Saito divergence.
       IS-NMF (Févotte, Bertin and Durrieu, 2009) gives ready multiplicative updates and scale invariance, so
       quiet wind notes count as much as the forte.
     - *c.* **Heavy tails for the unmodelled.** A Student-t in the log domain tolerates cells hit by coughs,
       page turns or a note the model lacks. Compare its fitted gains with the Gamma's on the 22 s to see how
       much outliers move the levels now.
159. **The likelihood over takes:** p(y | s) = ∫ p(y | take) p(take | s), approximated by moment
     matching with K takes' mean and variance per cell.
     - *a.* **Common random numbers.** Pair each candidate's takes with the same pajupilli seeds (streamSeed
       with the same instance), so differences between candidate scores carry little chaos noise even at K =
       2.
     - *b.* **Calibration check by rank.** Per cell, find the recording's rank among the K takes (a
       probability integral transform). A flat histogram means the take model is calibrated; a pile at the top
       means the renders lack room or level.
     - *c.* **Choose K by measurement.** On a 5 s excerpt, compute the score's spread at K = 2, 4, 8. Stop at
       the K where the standard error falls under the typical difference between competing transcriptions.
160. **Variational Bayes over the gains** with log-normal priors, so REG becomes a prior precision.
     - *a.* **Laplace approximation.** After a Gauss-Newton fit, take the inverse Hessian as the posterior
       covariance of the log gains. It is cheaper than variational Bayes and gives the same answer when the
       posterior is near Gaussian.
     - *b.* **Priors from written dynamics.** Centre each log-gain prior on its dynamic mark (the opening's
       piano, the tutti forte) with σ ≈ 3 dB. The transcription then carries dynamics marks that the prior
       made consistent.
     - *c.* **Existence from the posterior.** Delete a note when its gain posterior puts 95 % of its mass
       below −30 dB relative to its part. Note existence becomes a statistical decision, not a threshold set
       by hand.
161. **Empirical Bayes for REG:** the prior variance by type-II maximum likelihood, not by hand
     (it is 0.05 now).
     - *a.* **Cross-validation.** Hold out every fourth block of frames and bands, fit on the rest, and pick
       REG by the held-out error. It needs no likelihood model, only fits.
     - *b.* **One prior per family.** Estimate the prior variance separately for strings, woodwinds and horns
       by type-II maximum likelihood. The violins have many notes to learn from; the horns' few pedals need a
       tighter prior.
     - *c.* **L-curve or GCV.** Plot the residual against the gain roughness for REG over three decades and
       take the corner, or use generalised cross-validation (Golub, Heath and Wahba). Both are standard for
       Tikhonov problems like this one.
162. **Hierarchical gains:** note gain ~ N(phrase curve, σ²), phrase curve ~ a Gaussian process in
     time per part. This joins the owner's curves idea with per-note detail.
     - *a.* **Piecewise linear phrase curves.** Use knots at the bar lines and fit the curve by least squares,
       with notes deviating by σ = 1.5 dB. Simpler than a Gaussian process and easy to write as hairpins.
     - *b.* **One orchestra curve plus part offsets.** A conductor shapes the whole orchestra: fit one shared
       curve over time (the rise into the first tutti forte) and a constant offset per part. Per-part curves
       only where the shared one fails.
     - *c.* **A Kalman level tracker per part.** State = level and slope in dB, a random walk on the slope.
       The RTS smoother gives the phrase curve with its uncertainty and runs in linear time.
163. **A Gaussian process kernel** that is smooth plus periodic at the bar, for the metric accents.
     - *a.* **An explicit accent vector.** The movement is in cut time; fit one accent per eighth position in
       the bar per part (8 numbers). Easier to inspect than a kernel, and it shows directly whether the
       violas' eighths are even.
     - *b.* **Two periods.** Sum periodic kernels at the bar and the half bar, since cut time has two beats.
       Each gets its own amplitude, so the fit decides which metric level carries the accents.
     - *c.* **Falsify by evidence.** Compare the marginal likelihood of smooth-only and smooth-plus-periodic
       kernels per part. If the violas' accompaniment gains nothing, the metric accents are not audible
       through the room and the kernel is dropped.
164. **Group sparsity (group lasso)** by instrument, so that few instruments explain the sound.
     - *a.* **Groups by instrument and phrase.** Make groups of instrument × phrase, so a family enters for a
       phrase (the winds entering) rather than as scattered notes. Isolated wind notes inside a string passage
       then cost a whole group.
     - *b.* **Automatic relevance determination.** One precision hyperparameter per instrument, learned by
       sparse Bayesian learning (Tipping, 2001). Families with no support switch themselves off without a
       hand-set penalty.
     - *c.* **Ablation test.** Remove each family entirely and measure the Zimtohrli loss. K. 550 has no
       trumpets or timpani; a family whose removal costs less than the take spread is not in the recording.
165. **Minimum description length:** a note costs bits and must pay for itself. This is the README's
     "code length", formalised as BIC or MDL.
     - *a.* **Bits from the music prior.** A note the music language model predicts (the next note of a
       repeated motif) costs few bits, a surprising one many. Code length then favours idiomatic notes over
       spectral accidents.
     - *b.* **BIC against AIC.** Run note pruning with both penalties and list the notes on which they
       disagree. Those borderline notes are the ones to render in A/B and listen to.
     - *c.* **A perceptual price.** A note must improve Zimtohrli by more than the spread between paired
       takes. This prices notes in the judge's own units instead of in bits.
166. **A convex relaxation first:** NNLS activations on fixed templates (convex), then notes by
     hysteresis rounding.
     - *a.* **Templates with the room.** Convolve each template in time with the church room's band decays, so
       the activations are dry onsets. The convex problem stays convex and the room stops being paid for by
       extra notes.
     - *b.* **Rounding by dynamic programming.** Round each pitch's activation by a two-state Viterbi with a
       switch cost, instead of hysteresis. The cost has one parameter with a clear meaning: the price of a
       note boundary.
     - *c.* **Use the dual.** Pitches with zero activation but a near-zero KKT gradient are the near-misses.
       List them as candidate births for the discrete search of 152.
167. **A total-variation penalty** along time: activations are piecewise constant.
     - *a.* **Second-order TV.** Penalise changes of slope rather than of level, so a crescendo ramp costs
       nothing and only kinks cost. This suits hairpins and messa di voce.
     - *b.* **Exact one-dimensional solvers.** Solve per pitch with Condat's direct 1D TV algorithm (2013) or
       the taut-string method. They are exact and linear time, so TV costs little.
     - *c.* **Weighted by the metre.** Lower the TV weight at beats and bar lines, where note changes belong.
       The penalty then prefers boundaries on the grid without forcing them.
168. **Parametric activations:** a start, an end and a level per note, fitted by gradient through
     soft steps.
     - *a.* **Annealed soft steps.** Use sigmoid edges whose width falls from 50 ms to 5 ms during the fit.
       Gradients are useful early and the final edges are sharp.
     - *b.* **Family attack and release shapes.** Add a rise time and a release per family: a bowed swell near
       80 ms, a round horn attack, a quick wind tongue. The level is then not spent explaining the edge shape.
     - *c.* **Snap and refit.** After the gradient fit, quantise starts and ends to the eighth grid at the
       measured tempo, refit only the levels, and compare losses. If snapping loses little, the grid version
       is the score.
169. **Fractional time shifts of stem pictures** by interpolation, so start times get gradients.
     - *a.* **Shift in the complex domain.** Apply the fractional shift as a phase ramp on the complex STFT
       before taking magnitudes. Interpolating magnitudes smears attacks; the phase ramp keeps them.
     - *b.* **Cross-correlation instead of gradients.** Correlate each stem's onset envelope with the
       recording's band envelope and refine the peak by parabolic interpolation. It gives start times without
       a gradient and without local minima.
     - *c.* **Shift priors by player.** Bound shifts to about ±30 ms of the beat for strings, and allow the
       double bass to sound early (the project's rule: 26 ms at E1, halving per octave). The fit then cannot
       drift a part off the ensemble.
170. **Stems stretched in their sustain** for new durations, instead of a render per duration.
     - *a.* **Stretch only the middle.** Time-stretch the sustain with WSOLA or a phase vocoder and keep the
       attack and the release untouched. Vibrato rate changes slightly; measure how much.
     - *b.* **Interpolate between two renders.** Render each pitch at two durations and interpolate the
       envelope in the log domain. Bow changes and breath come from real renders instead of a stretch.
     - *c.* **Where stretching fails.** Winds and horn pedals stretch well; bowed notes over about 1 s contain
       bow changes and vibrato phase. Stretch winds, render strings, and test the boundary on the violins'
       long notes.
171. **Gauss–Newton on the gains:** the problem is nearly linear in power.
     - *a.* **Levenberg-Marquardt.** Damp the Gauss-Newton step with a factor tied to the take variance. It
       stays stable where two gains trade off (a unison of violins and flute).
     - *b.* **Linear first, log second.** In power the model is exactly linear, so solve NNLS exactly first,
       then refine with Gauss-Newton on the log loss. The start is already at the linear optimum.
     - *c.* **Weights from the judge.** Weight bands by the loudness model's slope (ERB band loudness against
       level), a cheap stand-in for Zimtohrli's gradient. The fit then spends its accuracy where the judge
       listens.
172. **Multiplicative updates** with fixed templates: nonnegative, fast and stable.
     - *a.* **Choose beta.** Multiplicative updates exist for the whole beta-divergence family (beta 0 is
       Itakura-Saito, 1 is KL, 2 squared error). Pick beta by held-out frames rather than by habit.
     - *b.* **HALS.** Hierarchical alternating least squares (Cichocki and Phan) updates one activation row at
       a time in closed form and converges much faster than plain multiplicative updates.
     - *c.* **Zeros as constraints.** Multiplicative updates keep zeros at zero. Initialise impossible cells
       to zero (horn notes off the crook's series, notes out of range) and the constraint is enforced for
       free.
173. **Coordinate descent with exact line search** per note, in closed form for squared errors.
     - *a.* **Loud notes first.** Order the coordinates by expected loudness: the violins' melody, then the
       basses, then the violas, then the winds. Quiet notes are fitted against an already good background.
     - *b.* **Block descent per part.** Solve one part's gains completely, then the next, cycling. Within a
       part the system is small and well conditioned.
     - *c.* **Newton per coordinate in log.** The log loss has no closed form, but one Newton step per
       coordinate with the exact second derivative is nearly as cheap and converges in a few sweeps.
174. **The real inverse in windows:** per window, solve min ‖y − Σ g_i S_i‖ with g ≥ 0 exactly by an
     active set. That is the global optimum of the linear part.
     - *a.* **Warm-started Lawson-Hanson.** Overlap windows by 50 % and start each window's active set from
       the previous one. Lawson-Hanson then needs few pivots per window.
     - *b.* **Constraints across windows.** Add a box: a part's total level in a window within ±3 dB of its
       neighbours. A small quadratic program keeps the gains from jumping between windows.
     - *c.* **Is the linear optimum the judge's?.** Render the exact NNLS gains and the current fitted gains
       on 5 s and compare Zimtohrli. If the linear optimum loses, the power-domain error is the wrong target.
175. **Tikhonov in the log domain** as a pseudo-inverse with smoothness.
     - *a.* **Smooth along frequency too.** Use a 2D Laplacian over time and band, since the room and the
       chain colour neighbouring bands alike. This curbs ringing in isolated bands.
     - *b.* **Discrepancy principle.** Choose λ so that the residual norm equals the expected noise from take
       variance. No hand tuning and no held-out data.
     - *c.* **Invert the room, not the gains.** Apply log-domain Tikhonov to deconvolve the recording's band
       envelopes from the room's decay. The output is a dry envelope to fit against dry stems.
176. **The exact inverse of a one-pole room per band:** x[t] = (y[t] − a·y[t−1]) / (1 − a), with
     a from the measured RT, projected to x ≥ 0. A dry envelope in one line, with its noise
     controlled by the floor (the owner's "real inverse" of the room).
     - *a.* **Two poles.** The recording decays near 25 dB/s while notes are held and 6 dB/s after ends, which
       one pole cannot show. Fit an early and a late pole per band and invert both.
     - *b.* **A noise-aware floor.** The inverse amplifies noise in quiet bands. Clamp x at the recording's
       band noise floor plus 6 dB, and smooth y by 10 ms before the difference.
     - *c.* **Validate on pajupilli.** Render a passage dry and in the church, invert with the church's RT per
       band, and compare with the dry envelope. The error found there is the method's own, measured before it
       meets Mozart.
177. **Richardson–Lucy deconvolution** per band, with the room kernel in time: nonnegative and
     multiplicative.
     - *a.* **Blind Richardson-Lucy.** Alternate between the dry signal and the room kernel, with the kernel
       constrained to an exponential per band. The RT is then estimated, not assumed.
     - *b.* **RL with total variation.** Add a TV term to the multiplicative update (Dey et al., 2006) so that
       noise does not grow after many iterations. The stopping count stops mattering much.
     - *c.* **Stop by onsets.** Stop iterating when the count of detected onsets per band stops changing. That
       is the quantity the transcription needs, and it shows when iterations only add noise.
178. **A Kalman (RTS) smoother:** the dry band energy as the state, the reverberant energy as the
     observation through the room's AR(1). It gives the dry estimate with its uncertainty.
     - *a.* **Learn a by EM.** Estimate the AR coefficient per band inside the Kalman framework by EM (Shumway
       and Stoffer). The room comes out of the recording itself.
     - *b.* **Switching Kalman.** Two regimes per band: note held and note ended, each with its own decay. The
       25 and 6 dB/s rates become regime parameters, and the regime path marks note ends.
     - *c.* **State in dB.** Let the dry level in dB follow a random walk and observe power through an
       extended Kalman filter. Quiet and loud passages get the same relative precision.
179. **A particle filter** over the pitches' on/off states, with the room dynamics.
     - *a.* **Rao-Blackwellised.** Sample only the on/off states and integrate the band energies analytically
       with a Kalman filter per particle. Far fewer particles are needed.
     - *b.* **Particles over harmony.** Let particles carry a chord label (G minor, D7, ...) and draw pitches
       from it. The state space shrinks from 2^pitches to a few dozen chords.
     - *c.* **Forward against smoothed.** Run the filter forward only and compare with the offline result.
       Where they disagree, the room hides a note end that only later frames reveal.
180. **A factorial HMM,** one binary chain per pitch, with additive power and the room in the
     emission, inferred by Gibbs sampling.
     - *a.* **Structured variational inference.** Replace Gibbs sampling with the structured mean-field method
       of Ghahramani and Jordan (1997). It is deterministic and much faster on 88 chains.
     - *b.* **Three states per pitch.** Use off, attack and sustain states, so the emission can include the
       attack's noise and fast rise. Onsets then come from the model, not from a separate detector.
     - *c.* **One chain per part.** Monophonic parts (violin I, flute, oboe) get one chain with pitch as the
       state. Voice leading enters as transition probabilities, and a part cannot play two notes at once.
181. **Expectation propagation** for the additive Gamma model.
     - *a.* **Laplace first.** A Laplace approximation in the log-gain space is far simpler. Run it first;
       adopt EP only where its marginals disagree with sampling.
     - *b.* **Takes as EP sites.** Treat each take as a site factor, so the chaos of the bowed strings is
       approximated site by site. The posterior then reflects how much takes disagree.
     - *c.* **Check the need.** Sample the gain posterior on a 5 s excerpt and test how Gaussian it is in the
       log domain. If it is near Gaussian, EP buys nothing over Laplace.
182. **Optimal transport** along log-frequency as the loss, tolerant of tuning and vibrato.
     - *a.* **Unbalanced transport.** Use unbalanced optimal transport (Chizat et al.), so a level difference
       is not forced into a frequency move. Mass is created or removed at a cost.
     - *b.* **Entropic transport in two dimensions.** Transport over time and log-frequency together with
       Sinkhorn iterations (Cuturi, 2013). One loss tolerates both vibrato and small timing spread.
     - *c.* **Tune first, transport second.** The recording sits at A ≈ 459, about 74 cents over 440. Estimate
       the tuning separately and let transport absorb only ±30 cents, so a global tuning error cannot hide
       inside the loss.
183. **Soft-DTW as a time-tolerant loss.**
     - *a.* **A hard band instead.** Constrained DTW with a Sakoe-Chiba band of ±50 ms keeps alignment local.
       It is exact, cheap and harder to fool than soft-DTW.
     - *b.* **The path as the tempo.** Read the conductor's tempo curve from the DTW path and write it into
       the MusicXML as tempo changes. The alignment becomes part of the result.
     - *c.* **Score following first.** Align the recording with a render of the published opening. The path
       gives timing priors for every note before transcription begins.
184. **Coarse to fine in time:** 200 ms frames, then 20 ms.
     - *a.* **Coarse to fine in frequency.** Fit octave bands, then third-octave bands, then semitones. The
       bass line and the horns settle before pitch detail is asked for.
     - *b.* **The musical hierarchy.** Fit by bars, then beats, then eighths. The levels match the metre
       instead of arbitrary frame sizes.
     - *c.* **A constant-Q pyramid.** Build the spectrogram pyramid with a constant-Q transform halved per
       level. Low notes get long windows at every scale.
185. **Homotopy:** fit blurred spectrograms first, then sharpen.
     - *a.* **Blur both sides alike.** Blur the recording and the render with the same kernel at each stage.
       Their shared blur hides the room's mismatch early and is removed in steps.
     - *b.* **Scale-space continuation.** Track the minimum through Gaussian blurs of 100, 50, 25 and 10 ms.
       Each stage starts from the previous minimum.
     - *c.* **Stable notes.** Notes that survive at every blur level are reliable; notes that appear only at
       the finest are suspects. Mark them for listening.
186. **Annealed regularisation:** REG starts high and falls.
     - *a.* **The opposite schedule.** Start with low REG to fit everything, then raise it and prune: backward
       elimination. Compare the note sets the two schedules end with.
     - *b.* **A measured schedule.** Halve REG per outer iteration and stop when the held-out score stops
       improving. The final REG is chosen by data.
     - *c.* **Per family.** Let the strings' REG fall first and the winds' later. The dominant strings settle
       before the winds' quiet chords are fitted.
187. **SPSA:** finite differences with common random numbers for the global knobs.
     - *a.* **Seeds shared by the pair.** Render the plus and minus perturbations with the same pajupilli
       seeds. The chaos cancels in the difference and SPSA needs fewer iterations.
     - *b.* **Antithetic evolution strategies.** Estimate the gradient from several antithetic Gaussian
       perturbations. It averages better than one SPSA direction when knobs interact.
     - *c.* **A small concrete knob set.** Start with three knobs: room RT60, pre-delay and the chain's tilt
       in dB per octave. With two renders per iteration, 30 iterations is 60 renders.
188. **CMA-ES** for small, noisy parameter sets (room, chain, sections).
     - *a.* **Bayesian optimisation.** For up to 10 knobs and few renders, a Gaussian-process model with
       expected improvement uses each render better than CMA-ES.
     - *b.* **Nelder-Mead with resampling.** Re-render the best point each round to avoid keeping a lucky
       take. Cheap and adequate for three or four knobs.
     - *c.* **The decay as a second objective.** Add the mismatch in decay rates (25 and 6 dB/s in the
       recording) as an extra term. The room knobs then aim at the measured decay as well as at Zimtohrli.
189. **Ensemble Kalman inversion:** derivative-free, at home with a chaotic forward model. An ensemble
     of renders updates the parameters through covariances.
     - *a.* **Multiple data assimilation.** Use the ensemble smoother with multiple data assimilation (Emerick
       and Reynolds, 2013): a few damped updates instead of one. It is more stable when the response is
       nonlinear.
     - *b.* **Localise by band.** With about 20 renders for 5 parameters, spurious correlations are large. Let
       each parameter update only from the bands it can affect, as in ensemble localisation.
     - *c.* **The spread as the answer.** Report the ensemble's final spread on the room parameters. A wide
       RT60 spread says the recording does not decide the room.
190. **Monte Carlo EM** with chaos as the latent variable.
     - *a.* **Stochastic approximation EM.** Use SAEM (Delyon, Lavielle and Moulines, 1999): one new take per
       iteration, averaged with a falling step. It converges without many takes per step.
     - *b.* **Weight the takes.** In the E step, weight each take by its fit to the recording (importance
       weights). The M step then fits gains to the takes the recording resembles.
     - *c.* **Without chaos.** Render with the chaos frozen, if pajupilli can, and compare the fitted gains.
       If they agree, the latent chaos can be left out.
191. **Identifiability:** the Fisher information from the stems tells what the recording can decide
     (violin against viola in unison often not). Don't fit what isn't identifiable.
     - *a.* **Profile likelihood.** For a pair such as violin I and violas in unison, plot the likelihood
       along their level difference with all else re-fitted. A flat profile says the recording cannot split
       them.
     - *b.* **The musician decides the unidentifiable.** When the recording cannot tell, write the note where
       the idiom puts it: the melody in violin I, the repeated eighths in the violas.
     - *c.* **Merge, then report.** Fit the sum of non-identifiable gains as one parameter and report it as a
       combined level. Fewer parameters, and no level split guessed in silence.
192. **Cramér–Rao bounds on the gains:** how precise a level can be, and when to stop polishing it.
     - *a.* **Bootstrap over takes.** Refit the gains with each take and use the spread as the empirical
       precision. It includes the chaos, which the Fisher bound does not.
     - *b.* **A stopping rule.** Stop polishing a gain when its last change is under half its bound's standard
       deviation. The fit no longer chases noise.
     - *c.* **Compare with hearing.** A level just-noticeable difference is about 1 dB. A gain known to 0.3 dB
       is already finer than a listener hears.
193. **Tie repeated phrases:** a motif and its repetition share parameters.
     - *a.* **Soft ties.** Penalise λ‖θ1 − θ2‖² between a motif and its repeat instead of forcing equality.
       The conductor may shape the repeat differently.
     - *b.* **The sequence a step lower.** The opening phrase (E♭–D–D from the upbeat) returns a step lower.
       Tie the rhythm and the relative levels, transpose the pitches, and fit only one set of shape
       parameters.
     - *c.* **Notes tied, levels free.** Share pitches and rhythms between a phrase and its repeat but leave
       levels free. A repeat played softer is common; a repeat with other notes is rare.
194. **A self-similarity matrix** of the recording, to transcribe repeats jointly and average their
     noise.
     - *a.* **Chroma features.** Build the matrix on CENS chroma (Müller), which ignores timbre and is robust
       to the room. Repeats show as diagonals even when the dynamics differ.
     - *b.* **Average, then transcribe.** Align the repeats and average their spectrograms. The noise of each
       falls by √n, and the average is transcribed once.
     - *c.* **Structure from the score.** In 22 s there are few repeats. Take them from the published phrase
       structure instead of discovering them.
195. **Transposition-invariant self-similarity** for sequences (the motif a step lower).
     - *a.* **Shifted chroma.** Compute the matrix under all 12 circular chroma shifts and keep the best per
       cell (transposition-invariant SSM, Müller). The motif a step lower is found.
     - *b.* **Correlation along pitch.** Cross-correlate CQT patches along the log-frequency axis. The shift
       is found to a fraction of a semitone.
     - *c.* **Diatonic transposition.** In G minor, a sequence a step lower changes some intervals from
       semitone to whole tone. Match by scale degrees, not semitones.
196. **Nonnegative tensor factorisation** over pitch × time × instrument × channel.
     - *a.* **Fixed instrument spectra.** Use PARAFAC with the instrument mode fixed to spectra from
       pajupilli's stems. Only activations and channel gains are learned.
     - *b.* **Tucker instead.** A Tucker core lets one pitch pattern be shared by several instruments (unison
       doubling). PARAFAC forces one pattern per instrument.
     - *c.* **The channel mode as a pan.** The channel factors give each instrument's pan directly. Use them
       as the position cue of 229.
197. **Multichannel NMF with spatial covariances** (Sawada; Ozerov and Févotte) for stereo orchestra.
     - *a.* **Rank-1 spatial model.** ILRMA (Kitamura et al., 2016) keeps one spatial direction per source.
       Cheaper and more stable than full-rank covariances.
     - *b.* **Initialise from pajupilli.** Render the stems in stereo with the seating pajupilli uses and take
       their spatial covariances as the start.
     - *c.* **Check the coherence.** Measure inter-channel coherence per band. If the church-like room makes
       it fall below about 0.3 above 500 Hz, spatial cues help only below.
198. **Convolutive sparse coding with note-event patches** (stems with attack and room): the inverse
     drum machine idea (Torres et al. 2025) for pitched notes.
     - *a.* **Patch length from the room.** Make each patch the attack plus about 300 ms of room, per
       instrument and pitch class. The tail is then part of the event, not new notes.
     - *b.* **Patches learned from the recording.** Shift-invariant PLCA (Smaragdis and Raj) learns patches
       from the recording, starting from pajupilli's. The patches move toward the real room.
     - *c.* **Only where events are short.** Use convolutive coding for the violas' repeated eighths and the
       bass's quarters; fit the horns' long pedals with sustained templates instead.
199. **Analysis-by-synthesis through a differentiable synthesiser** (Kawamura et al.'s DDSP mixture
     model) as a fast proxy of pajupilli, with the fitted parameters checked by real renders.
     - *a.* **A differentiable room.** Learn the room's per-band decay inside the DDSP proxy. The 25 against 1
       dB/s mismatch is fitted there instead of paid for by note levels.
     - *b.* **Gradient only, step by pajupilli.** Take the direction from DDSP but accept a step only after a
       pajupilli render confirms it (trust region). The proxy cannot lead the fit astray.
     - *c.* **Distil pajupilli.** Train the proxy on pajupilli renders of each instrument, which are unlimited
       and exactly labelled. The proxy then imitates the forward model, not a generic synth.
200. **Alternate the inverse with a learned prior** (plug-and-play): one gradient step on the data
     term, then a denoising step by the music prior (I).
     - *a.* **Regularisation by denoising.** Use RED (Romano, Elad and Milanfar, 2017), which turns the
       denoiser into an explicit regulariser with a clear objective. Convergence is easier to check.
     - *b.* **A symbolic denoiser.** Snap the piano roll to the music language model's best few continuations
       after each data step. The prior acts on notes, not on images.
     - *c.* **Harmony as the denoiser.** Without learning: remove or move notes that clash with the bar's
       chord in G minor unless they are passing notes. Simple and auditable.

## G. Instruments: hearing the timbre through the porridge (201–245)

201. **The family from behaviour in time** (README): a bowed note swells and has vibrato, a wind note
     starts with breath, a horn's attack is round.
     - *a.* **Three measured cues.** Measure the rise time, the vibrato rate (5–7 Hz) and the onset noise in
       2–8 kHz per note. Each family has a typical triple.
     - *b.* **An envelope HMM.** One HMM per family over the stages attack, sustain and release, with
       durations. The family is the HMM with the highest likelihood.
     - *c.* **Compare with the stems.** Correlate each note's envelope with pajupilli's stems of every family
       at that pitch. The best match names the family.
202. **The spectral centroid against pitch,** a curve per family.
     - *a.* **Slope instead of centroid.** Use the spectral slope in dB per octave over harmonics 1–8. The
       room's colour shifts the centroid more than the slope.
     - *b.* **Curves by dynamics.** Measure centroid-against-pitch curves from pajupilli's stems at p and f. A
       note is then placed on both family and dynamic.
     - *c.* **Correct the room's tilt.** The church loses highs faster than lows. Measure the tilt of the
       recording's decay tails and remove it before comparing centroids.
203. **The odd/even harmonic ratio and the formants:**
     - the clarinet's odd harmonics;
     - the flute's strong fundamental and few harmonics;
     - the oboe's nasal formant near 1–1.5 kHz;
     - the bassoon's near 500 Hz;
     - the horn's dark 350–500 Hz;
     - the strings' body modes.
     - *a.* **Clarinets as a test.** Strong odd harmonics in held chords would mean clarinets. Their absence
       supports the first version of K. 550.
     - *b.* **Cepstral comparison.** Compare low-order cepstra per note with the stems'. They capture formants
       and odd/even shape in a few numbers.
     - *c.* **Harmonic vectors.** Per note, normalise the first 12 harmonic amplitudes and compare with each
       stem by cosine similarity. A direct, listener-like comparison.
204. **Formants fixed in frequency, not in pitch,** as each instrument's fingerprint, from a
     source-filter fit per instrument.
     - *a.* **Pooled LPC.** Fit one LPC envelope across many notes of one instrument. The formants stay where
       they are while the pitch moves.
     - *b.* **True envelope.** Estimate each note's envelope by the true-envelope method (Röbel) and average
       across pitches. Formants appear where the envelopes agree.
     - *c.* **Back to pajupilli.** Compare the recording's fitted formants with pajupilli's oboe and bassoon
       bodies. Differences suggest changes to pajupilli's instruments, not only to the score.
205. **Vibrato signatures:** many vibratos in a string section (chorus), one in a flute or oboe,
     none in a Classical horn or clarinet.
     - *a.* **Track high partials.** Track the 5th and higher harmonics, where vibrato's frequency swing in Hz
       is largest. Depth and rate are read more reliably there.
     - *b.* **Era decides the vibrato.** Period strings use little vibrato. Decide the recording's practice
       first (227) and only then read vibrato as an instrument cue.
     - *c.* **Beating in the section.** A section's many vibratos average to slow amplitude beating at 1–4 Hz.
       Use the amplitude modulation spectrum, which survives the room better than the pitch track.
206. **Line width:** a section's partials are broadened by the players' detuning, while a solo wind's
     are sharp. This tells section strings from solo winds in the same register.
     - *a.* **Measure high up.** Measure width at the 8th harmonic or above with a long, zero-padded window.
       Detuning in Hz grows with harmonic number there.
     - *b.* **Room and vibrato also widen.** Vibrato and room smear widen lines too. Compare width across
       harmonics: detuning grows with harmonic number, room smear does not.
     - *c.* **Calibrate with pajupilli.** Render the string section with 4, 8 and 12 players and measure
       width. The curve turns width into a player count.
207. **The width of each note's partials** as a feature: wide means a section, narrow a solo.
     - *a.* **Width against harmonic number.** Fit width as a function of harmonic number: proportional for
       detuning, constant for amplitude modulation and room. The fit separates the causes.
     - *b.* **Autocorrelation decay.** Track each partial's complex amplitude and measure how fast its
       autocorrelation decays. A fast decay means many detuned players.
     - *c.* **Width as a knob.** Use the measured width to set pajupilli's section detune spread. The feature
       then improves the render, not only the classification.
208. **Attack noise:** the flute's breath, the oboe's reedy buzz, the horn's blip, the bow's scratch.
     - *a.* **Noise before the harmonics.** Measure band-limited noise in the 50 ms before the harmonics rise.
       Breath, reed buzz and bow scratch differ in band.
     - *b.* **Spectral flatness at onset.** Flatness in the first 30 ms is a simple single number per note.
       Compare it with the stems' at the same pitch.
     - *c.* **Only at clean entries.** The room masks attack noise from previous notes. Use the cue only at
       entries after rests, such as the winds entering.
209. **Mozart's orchestration:** winds double strings at the octave in tutti and hold chords and
     pedals in piano passages.
     - *a.* **Doubling probabilities.** Encode as prior probabilities per texture: in tutti, the flute doubles
       violin I at the octave with probability p; in piano, winds hold chords.
     - *b.* **The score as a prior.** Use the published K. 550 orchestration as a prior, not as the answer.
       The fit can still disagree where the recording does.
     - *c.* **The balance a conductor asks for.** In piano passages the winds hold chords under the violins'
       melody. Expect them several dB under the strings and penalise wind levels above the melody.
210. **Natural horns.** K. 550's horns are in B♭ alto and in G, and natural horns play only their
     crook's harmonic series (stopped notes aside). Restrict horn pitches to those series, which
     removes impossible horn notes. A loud horn G2 in the quiet opening is suspicious.
     - *a.* **Stopped notes with a cost.** Allow stopped notes, but with a cost and a darker, softer template.
       Mozart used them sparingly.
     - *b.* **A harmonic prior.** Give harmonics 4 to 12 of each crook a high prior and others low. The horn's
       practical register is encoded, not only the series.
     - *c.* **Count the impossibles.** List the horn notes in the current transcription that lie off both
       series. Their number is a quick check of the fit.
211. **Ranges per instrument:** the flute from D4 (Mozart's top near F6), the oboe from C4, the
     bassoon from B♭1, the violin from G3, the viola from C3, the cello from C2 and the contrabass
     down to E1 sounding. Reassign notes outside a range.
     - *a.* **Soft ranges.** Use falling probabilities at the extremes (tessitura) rather than hard limits. A
       note at the edge needs more evidence.
     - *b.* **The bass's octave.** The contrabass sounds an octave below its written part. Check the 41–80 Hz
       energy to decide whether a low note is the bass's octave.
     - *c.* **Mozart's own ranges.** Take ranges from the K. 550 parts themselves. They are narrower than the
       instruments' and sharper as priors.
212. **Idioms:** fast repeated notes in the violas, quarter-note bass lines, flute lines doubling
     the melody in tutti.
     - *a.* **Detect the patterns.** Find repeated notes at eight per bar on one pitch: likely the violas.
       Quarter-note lines in the low register: the bass.
     - *b.* **Learn idioms from scores.** Train n-grams of rhythm and interval per instrument on Mozart's
       symphonies. The idioms then come from data.
     - *c.* **Idioms as moves.** Make each idiom a discrete move: fill a bar with repeated eighths, double a
       line an octave up. The search proposes idiomatic changes.
213. **Assignment as constraint satisfaction:** each line goes to one family consistent with range,
     timbre, idiom and orchestration.
     - *a.* **Integer programming.** Write the assignment as an integer program with soft costs per
       constraint. A solver finds the best assignment of all lines at once.
     - *b.* **Weighted MaxSAT.** Encode the rules as weighted clauses. Mature solvers handle hundreds of lines
       quickly.
     - *c.* **By voice leading.** Assign by continuity: a line goes to the instrument whose previous note is
       nearest. A Viterbi pass over lines does this.
214. **A classifier per note** on the centroid, odd/even ratio, vibrato rate and depth, attack time
     and line width, trained on pajupilli's stems (unlimited data).
     - *a.* **Trees against a small CNN.** Compare gradient-boosted trees on the listed features with a small
       CNN on CQT patches. Trees are easier to explain.
     - *b.* **Train in porridge.** Train on stems mixed with other parts and the church room. The classifier
       then learns features that survive masking.
     - *c.* **Measure the domain gap.** Compare accuracy on held-out pajupilli notes with accuracy on exposed
       recording notes. The gap measures pajupilli's bias.
215. **The same classifier trained on real isolated samples** (University of Iowa, Philharmonia),
     against pajupilli's bias.
     - *a.* **More real data.** Add the RWC instrument database and TinySOL to Iowa and Philharmonia.
       Different rooms and players reduce bias.
     - *b.* **Pretrain then fine-tune.** Train on pajupilli, then fine-tune on real samples. Pajupilli's
       volume and real samples' realism combine.
     - *c.* **Classify pajupilli.** Run the real-sample classifier on pajupilli renders. Misclassifications
       show where pajupilli's timbre differs from real instruments.
216. **Dynamics from timbre:** brightness rises with the dynamic. A note's brightness gives its
     dynamic independently of the room, the chain and the microphone distance.
     - *a.* **Invert a regression.** Fit centroid = f(pitch, dynamic) per instrument and invert it for the
       dynamic. Simple and inspectable.
     - *b.* **pajupilli's curve.** Use pajupilli's velocity-to-brightness curve at fixed pitch as the
       calibration. The written dynamic then renders back to the same brightness.
     - *c.* **Mozart's dynamics.** Mozart mostly writes p and f, and fp. Quantise the estimate to those marks.
217. **Brightness against level** tells a loud far note from a soft near one.
     - *a.* **A two-dimensional map.** Map (level, brightness) to (dynamic, distance) per note. Distance moves
       level only; dynamic moves both.
     - *b.* **Add direct-to-reverberant ratio.** The DRR separates near from far independently of dynamic.
       With brightness, it fixes both.
     - *c.* **Test with pajupilli.** Render one note at p near and f far with equal level at the microphone.
       Check the brightness cue separates them.
218. **A "who is playing" HMM** over orchestration states, switched per phrase.
     - *a.* **Semi-Markov.** Use a hidden semi-Markov model with phrase-length durations. The orchestration
       changes at phrase ends, not at random frames.
     - *b.* **States from the score.** Take the states from the score's textures: strings alone, strings with
       wind chords, tutti. Few states, well defined.
     - *c.* **Listen for entries.** A conductor cues entries. Detect wind entries as onsets with breath noise
       and use them as state changes.
219. **Unison doubling** (flute with violins): the composite spectrum lies between the two, so fit a
     two-instrument mixture per note.
     - *a.* **Two templates per note.** Fit violin and flute templates together per note by NNLS. The ratio
       tells the doubling.
     - *b.* **Chorus between them.** Unison doubling adds slow beating between the instruments. Its presence
       supports a doubling.
     - *c.* **Mozart's habit.** In piano passages Mozart rarely doubles the flute with the violins in unison;
       in tutti the octave is more common. Use this as the prior.
220. **Octave doubling** (flute above violins): its partials coincide with the violins' even
     harmonics, visible as excess even harmonics.
     - *a.* **Excess even harmonics.** Compare the violins' even harmonics with the stem prediction. An excess
       is the flute an octave higher.
     - *b.* **Onset asynchrony.** The flute and violins start a few ms apart. The offset helps separate the
       octave doubling.
     - *c.* **The flute's vibrato.** A flute's single vibrato on the even harmonics differs from the
       section's. Track it on the even harmonics only.
221. **Bassoon doubling the cellos:** excess near the bassoon's 500 Hz formant on bass notes.
     - *a.* **Two templates.** Fit cello and bassoon templates together on bass notes. The 500 Hz formant
       pulls the fit.
     - *b.* **The bassoon's tongue.** Bassoon notes start with a sharper, tongued onset than cellos' bowed
       swell. Look at the first 30 ms.
     - *c.* **By the score.** Check the published bassoon part against the bass line. If it doubles there,
       expect the formant.
222. **Horn pedals in a forte:** steady partials on the crook's notes over several bars.
     - *a.* **Long windows.** Use a 2 s window: horn pedals give stable partials over several bars. Strings'
       moving lines do not.
     - *b.* **The crook's notes.** Look only at the crooks' series pitches. A pedal off those is not the horn.
     - *c.* **Render and compare.** Render a horn pedal at f in pajupilli and compare its partials with the
       recording's.
223. **The symphony's version** (with or without clarinets) decided by sustained chords with odd
     harmonics. The evidence so far says no clarinets.
     - *a.* **Model comparison.** Fit with and without clarinets and compare BIC. The data decide.
     - *b.* **The oboe parts.** In the second version Mozart added clarinets and rewrote the oboe parts. If
       the oboe lines match the first version, there are no clarinets.
     - *c.* **Piano chords.** Odd harmonics are clearest in held chords at piano. Look there first.
224. **Oboe against flute** in one register by the oboe's formant.
     - *a.* **Attack noise.** The oboe's reed buzz and the flute's breath differ in band. Use the onset noise.
     - *b.* **Overlap only.** The question arises only where ranges overlap, about D4 to C6. Elsewhere the
       range decides.
     - *c.* **Vibrato by school.** Classical-era oboists and flutists differ in vibrato habits by school and
       recording era. Measure depth and rate on exposed notes first, and use the cue only if the two
       instruments separate there.
225. **Contrabass against cello** by the energy an octave below (40–80 Hz).
     - *a.* **The bass plays ahead.** The double bass sounds early by its wave's length. A lead of 10–26 ms at
       the low notes marks the bass.
     - *b.* **The octave ratio.** Compare 40–80 Hz with 80–160 Hz. A high ratio means the contrabass is
       present.
     - *c.* **One staff.** Mozart wrote one bass line for cellos and basses. Assume the bass doubles an octave
       below unless the low energy says otherwise.
226. **Section sizes** from line width and level (ten violins or six) for pajupilli's section knob.
     - *a.* **Section against solo wind.** Compare a section's level with a solo wind's at the same dynamic.
       The ratio gives the section size.
     - *b.* **Era as prior.** Big modern orchestras use larger string sections than period ones. Set the prior
       by era.
     - *c.* **Render and compare.** Render the opening with 6, 10 and 14 violins and compare Zimtohrli.
227. **Period instruments** (gut strings, little vibrato, natural horns, wooden flute) recognised.
     This switches pajupilli to historically informed rendering.
     - *a.* **The tuning.** A ≈ 459 is high for both modern and period practice. Test whether a speed error
       explains it: tempo and formants would shift together.
     - *b.* **Gut strings.** Gut strings have weaker high harmonics. Compare the strings' slopes with
       pajupilli's.
     - *c.* **The wooden flute.** A wooden flute has weaker highs and a breathier tone. Its slope is a period
       cue.
228. **The recording's era** (a 1960s big-orchestra recording against a 1990s period-instrument one)
     as a prior on tempo, vibrato and section size.
     - *a.* **Tempo.** Period recordings tend to take the Molto allegro faster. The tempo is a cue.
     - *b.* **The noise floor.** Tape hiss and its spectrum date a recording. Measure the floor in the
       quietest frames.
     - *c.* **Vibrato width.** Continuous wide string vibrato (over 20 cents) suggests a big-orchestra
       recording before the period movement. Measure it on the violins' long notes and use it with tempo and
       noise floor as three independent votes.
229. **Stereo position** as an instrument cue (first violins left, cellos right of centre).
     - *a.* **Onset level differences.** Measure the inter-channel level difference at onsets, before the room
       arrives (precedence effect).
     - *b.* **Antiphonal seating.** Period practice often seats the second violins on the right. Test both
       seatings.
     - *c.* **Pan as prior.** Use the pan as a prior on assignment, not as a decision.
230. **Distance:** the winds sit farther back, so their notes have a lower direct-to-reverberant
     ratio than the strings'.
     - *a.* **DRR per onset.** Estimate the direct-to-reverberant ratio at each onset. Lower values mean
       farther.
     - *b.* **Time of arrival.** The winds are a few metres farther: about 3 ms per metre later. Small but
       measurable at onsets.
     - *c.* **Place in pajupilli.** Feed the measured distances into pajupilli's seating in the church room.
       If the winds then render with the recording's DRR, the room fit no longer needs to turn wind notes
       down.
231. **Players in a section from the envelope's smoothness:** more players give a smoother envelope.
     - *a.* **Modulation depth.** Measure the amplitude modulation in 2–20 Hz. More players, less depth.
     - *b.* **Calibrate.** Render sections of different sizes in pajupilli and measure the smoothness.
     - *c.* **Attack only.** The room smooths the sustain. Use the attack segment, before the room fills.
232. **Hear through the porridge by what changes:** vibrato, attacks and glides survive masking
     where static spectra don't. Use modulation-domain features.
     - *a.* **Modulation spectrogram.** Use a modulation spectrogram (Atlas and Shamma). Vibrato and tremolo
       appear as peaks.
     - *b.* **Spectral flux per pitch.** Track the time derivative of the CQT per pitch. Onsets and glides
       stand out over static porridge.
     - *c.* **Common frequency modulation.** Harmonics of one source move together. Group them by coherent FM.
233. **The missing fundamental:** low notes may show weak fundamentals, so count harmonics, not only
     F0 energy.
     - *a.* **Subharmonic summation.** Sum energy at subharmonics of each peak (Hermes, 1988). The fundamental
       is inferred.
     - *b.* **Iterative multi-F0.** Use Klapuri's iterative estimator: detect, subtract, repeat.
     - *c.* **Check the chain.** The microphone and room may roll off lows. Measure the low end on exposed
       bass notes.
234. **Body resonances as fixed formants:** the violin's A0 near 280 Hz and B1 near 500 Hz.
     - *a.* **Long-term spectrum.** Average the spectrum of exposed string passages. Body peaks stand out.
     - *b.* **Compare with pajupilli.** Compare the A0 and B1 of the recording with pajupilli's and adjust.
     - *c.* **Violin against viola.** The viola's A0 lies lower, near 230 Hz. Use it to separate the two.
235. **Wind slurs** from the absence of re-articulation.
     - *a.* **No noise, continuous tracks.** A slur has no onset noise and continuous partial tracks. Detect
       both.
     - *b.* **Pairs.** Mozart often slurs in pairs. Use the pattern as a prior.
     - *c.* **Strings too.** Bowed slurs have no bow change. The same detector works for strings.
236. **Onset rise times per family:** strings 50–150 ms, winds 30–80 ms, horn 40–100 ms.
     - *a.* **Room-compensated rise.** Measure rise times on the room-inverted envelope (176) at exposed
       entries only. Raw rise times in a 4 s room are dominated by the room's build-up, not the player.
     - *b.* **Rise by dynamic.** Rise time shortens with dynamic: an fp or forte entry is faster than a piano
       one. Measure the slope per family on pajupilli's stems at three velocities and use it to read the
       dynamic too.
     - *c.* **Use as prior.** Make the per-family ranges the priors on the rise parameter of the parametric
       activations (168). A note fitted with a 20 ms rise is then unlikely to be a string note.
237. **Sustain shapes per family** (messa di voce in winds, bow-change dips in strings).
     - *a.* **Three parameters.** Fit rise, time of peak and fall rate per note. Families cluster: winds peak
       late with messa di voce, horns early, strings flat with dips.
     - *b.* **Bow length.** Bow-change dips recur at an interval set by bow length and bow speed, often near
       one per bar in slow notes. A regular dip spacing marks a bowed note.
     - *c.* **Room fills the dips.** The 4 s room fills dips of 50 ms. Look for them after the room inverse of
       176, or only in the direct-dominated first 100 ms after each bow change.
238. **Learn the recording's instruments from exposed moments,** and update each family's envelope
     there.
     - *a.* **Detect exposure.** Call a moment exposed when one part explains over 80 % of the band energy in
       the current fit. Those frames update only that part's envelope.
     - *b.* **The opening half bar.** The violas' eighths with the low strings sound before the violins'
       upbeat. That first half bar is the cleanest moment to learn the violas' envelope and the room together.
     - *c.* **MAP adaptation.** Update each family's envelope by MAP adaptation toward the exposed frames, as
       in GMM-UBM speaker adaptation (Reynolds, Quatieri and Dunn, 2000). Few frames move it little, many
       frames move it much.
239. **Template EM with pajupilli's stems as the prior,** so that the templates move toward the
     recording without forgetting what an oboe is.
     - *a.* **Dirichlet prior.** In PLCA a Dirichlet prior centred on pajupilli's stem spectrum keeps the
       template close, with its strength as the number of pseudo-frames. Set it to the stem's own frame count.
     - *b.* **Formant shifts only.** Allow the template to change only by a formant shift, a spectral tilt and
       a gain per band group. An oboe cannot become a flute in a few parameters.
     - *c.* **Report back.** Report the template's final changes per instrument as suggested pajupilli edits
       (body resonances, brightness). The fit then improves the forward model, not only the score.
240. **Weight bowed cells by their take variance:** the chaos is the strings'.
     - *a.* **Combined variance.** Weight each cell by 1 / (take variance + recording noise variance). Quiet
       cells with a steady noise floor are then not overweighted.
     - *b.* **More takes for strings.** Render more takes for strings (K = 8) than for winds (K = 2). The
       variance estimate is good where it matters and the cost stays low.
     - *c.* **Lower chaos for fitting.** Inverse: reduce pajupilli's bow chaos during fitting and restore it
       for the final render. Test whether the fitted levels change by more than 0.5 dB.
241. **Coughs and noises as their own class** (96).
     - *a.* **Short and broadband.** A cough is 100–300 ms, broadband from 200 Hz to 4 kHz and without
       harmonic peaks. Detect it by spectral flatness above 0.5 over that duration.
     - *b.* **Median filter.** A median filter over 300 ms in time per band removes short broadband events and
       leaves notes. The difference is the noise class.
     - *c.* **Mark and skip.** Mark noisy frames and give them zero weight in the fit, instead of modelling
       them. Test: fit with and without the mask and see whether any note was created to explain a noise.
242. **The two players of a wind part** (1st and 2nd) as two voices in one part.
     - *a.* **Divergence points.** Track where one wind line splits into two: unison before, two pitches
       after. Those points mark the second player's entries.
     - *b.* **Thirds and sixths.** Mozart's paired oboes and horns move mostly in thirds, sixths and octaves.
       Use those intervals as a prior on a second voice in one part.
     - *c.* **Two voices in one staff.** Write the two players as voices 1 and 2 of one MusicXML part, and
       render them as two players in pajupilli. The level then counts two players, not one louder.
243. **"a2" detected** from +3 dB and beating between two players in unison.
     - *a.* **Beating.** Two players in unison beat slowly, at 0.5–3 Hz from a few cents of detune. Detect it
       in the amplitude modulation spectrum of the held note.
     - *b.* **Score convention.** Mozart writes a2 mostly in tutti forte passages and for pedal notes. Make it
       the prior: a2 is likely in the forte, unlikely in the opening piano.
     - *c.* **Level is weak evidence.** A +3 dB difference hides under room and dynamic uncertainty. Beating
       is the more robust cue; require it before marking a2.
244. **Brass brightness in a forte** (cuivré) as a dynamics cue.
     - *a.* **Horns only.** K. 550 has no trumpets, so any brass brightness is the horns. A bright brass
       partial outside the horns' series is not brass.
     - *b.* **High-band ratio.** Measure the horn partials from 2 to 5 kHz against the fundamental on the
       pedal notes. A rise of 10 dB or more over the piano passages says forte.
     - *c.* **The pajupilli horn as ruler.** Render pajupilli's horn at mf, f and ff on the crook's notes and
       compare its brightness. The closest gives the dynamic mark.
245. **Solo passages as template-learning moments** for that instrument.
     - *a.* **Find the solos.** Mark passages where one wind part explains most of its band, using the fit
       itself. In this opening they are few; take any found.
     - *b.* **Learn carefully.** Limit adaptation so a short solo cannot overwrite the template: cap the
       change at 3 dB per band.
     - *c.* **Check by listening.** Render the adapted and the original template on the same solo and compare
       Zimtohrli and the owner's ear. Keep the adaptation only if both agree.

## H. Listening as a conductor (246–290)

246. **Read the texture as roles.** The opening of K. 550 is a melody (the violins in octaves), an
     accompaniment (the divided violas' eighths) and a bass (cellos and basses in quarters). Find
     the roles first, then the notes in each.
     - *a.* **Roles from modulation rates.** Classify each pitched track by its envelope modulation: steady
       eighths at about 7–8 Hz (half note ≈ 110) mark accompaniment, quarter pulses mark the bass, slow change
       with long notes marks the melody. Assign roles before any note search.
     - *b.* **Role as a latent per part and bar.** Give every part a role variable (melody, accompaniment,
       bass, pedal, doubling) per bar and fit it with the notes by EM, so a role change at the forte is
       allowed rather than forced.
     - *c.* **Falsify by a role swap.** Render the current transcription with the violin and viola notes of
       the first bars swapped; if Zimtohrli improves, the roles were misread.
247. **Melody first, then the bass, then the inner parts, then the doublings.** Each step explains
     sound the next one needn't.
     - *a.* **Layers as matching-pursuit atoms.** Subtract each layer's rendered spectrum before searching the
       next, and stop a layer when it removes less than 10 % of a band's residual energy.
     - *b.* **Order by audibility, not by role.** Rank the layers by how much Zimtohrli distance each removes
       when added alone; where the order differs from melody, bass, inner parts, doublings, the passage is
       unusual and deserves a closer look.
     - *c.* **Reverse order as a check.** Run a second pass with the bass first and the melody last; notes
       both orders agree on are firm, the rest go to a joint refit.
248. **Melody extraction by salience** (Melodia-style) for the top line.
     - *a.* **Harmonic summation plus Viterbi.** Compute Klapuri's harmonic sum with weights falling about 1/h
       over the violin I range (about 290–1200 Hz here) and track the contour with Viterbi, as Salamon and
       Gómez do.
     - *b.* **Mid channel for the melody.** The violins sit front and centre: take salience from the mid
       channel and compare with the side channel, so the line is separated from its reverberant echo.
     - *c.* **A violinist's continuity rule.** No violinist jumps an octave inside a slur; penalise octave
       jumps inside segments whose envelope shows no re-articulation.
249. **The bass line by itself,** with long windows and harmonic constraints.
     - *a.* **Time-domain pitch for the bass.** Low-pass to 250 Hz, use windows of about 190 ms, and run YIN
       rather than a spectral peak; this survives the basses' weak fundamental.
     - *b.* **Root-or-fifth prior.** Under the opening's i and V the bass is mostly on D and G or A; restrict
       candidates to root and fifth of the chord estimate and accept others only on strong evidence.
     - *c.* **The contrabass octave by itself.** Fit 30–60 Hz separately and decide per bar whether the
       contrabasses' lower octave is present; its absence would explain part of the bass gap.
250. **Accompaniment patterns recognised** (repeated eighth chords) and written with a consistent
     rhythm.
     - *a.* **Periodic onsets.** Mark runs where the 200–800 Hz onset function is periodic at the eighth-note
       period with low jitter; fix their rhythm to straight eighths.
     - *b.* **A rendered pattern as template.** Render one bar of the violas' eighths with pajupilli and
       cross-correlate it with the recording's spectrogram to find every bar where the pattern holds.
     - *c.* **Players keep a pattern.** Violists hold a figure for many bars; demand at least 3 dB of residual
       evidence before writing a different rhythm than the previous bar's.
251. **Voice leading:** inner voices move by step, so penalise their leaps.
     - *a.* **Interval costs from a corpus.** Use log-probabilities of inner-voice intervals from Classical
       string quartets (steps and repeats dominate) as the transition cost in each inner voice's Viterbi path.
     - *b.* **Assignment by least motion.** When two notes could go to two voices, assign them with the
       Hungarian algorithm on total semitone motion, so crossings stay rare.
     - *c.* **Broken chords exempt.** Arpeggiated or Alberti-like figures leap by design; detect their regular
       pattern and turn the step penalty off there.
252. **Harmony as a latent variable** per beat: notes are mostly chord tones, passing or neighbour
     tones.
     - *a.* **Chroma as a mixture.** Per beat, model chroma as a chord template plus a non-chord residual,
       with a prior that puts about 85 % of the energy on chord tones.
     - *b.* **The half note as the step.** In alla breve the harmony changes mostly per bar or half bar; set
       the latent's step to the half note and treat shorter changes as non-chord tones.
     - *c.* **A hand reduction as test.** Write a piano reduction of the first 20 bars by ear and compare its
       chords with the fitted latent; disagreements show where the model drifts.
253. **Chord recognition jointly with the notes** (an HMM over chords).
     - *a.* **A CRF instead of an HMM.** A linear-chain conditional random field takes chroma, bass pitch and
       onset strength together and is trained on annotated corpora; overlapping features are no problem for
       it.
     - *b.* **Factorial model.** One chain for the chords and one per voice, coupled by an emission that
       rewards chord tones; decode by alternating Viterbi passes if the joint state is too large.
     - *c.* **Boundaries only at bass changes.** A cheap version: allow a chord change only where the bass
       note changes or a tutti onset occurs.
254. **Functional harmony in G minor** as the prior: i, iv, V, VI, the Neapolitan, vii°7.
     - *a.* **Transitions from Mozart's minor keys.** Estimate chord-to-chord probabilities from the minor-key
       movements in the DCML Mozart annotations and use them as the transition matrix.
     - *b.* **A bass-degree prior.** Translate the functional prior into a prior on bass degrees (1, 4, 5, 6,
       and ♭2 or 4 under the Neapolitan), which the low spectrum constrains best.
     - *c.* **Cadential 6/4 as a pair.** Add i6/4–V as one unit; without it the decoder reads the 6/4 as a
       tonic and misplaces the cadence.
255. **Non-chord tones allowed where Mozart puts them:** the sighing appoggiatura E♭–D on strong
     beats.
     - *a.* **A two-note template.** Model the E♭–D sigh as a pair whose first note is longer and 2–3 dB
       louder, and search for it wherever the harmony implies D on a strong beat.
     - *b.* **Period practice on length.** Eighteenth-century appoggiaturas take the beat and often half the
       main note; let the split vary between 1:1 and 2:1 and fit it.
     - *c.* **Inverted check.** Flag every strong-beat non-chord tone that is not a step above a chord tone;
       such notes are more likely wrong pitches than appoggiaturas.
256. **Texture states:** tutti, strings alone, winds alone, solo, with transition probabilities.
     - *a.* **Family shares into an HMM.** Compute per-frame energy shares of string, wind and brass templates
       and decode tutti, strings, winds and solo with a minimum dwell of one bar.
     - *b.* **Transitions from scores.** Count bar-level texture changes in Haydn and Mozart symphony scores
       and use those counts as the transition matrix instead of a guess.
     - *c.* **The opening as pass/fail.** The opening is strings alone until the winds' first chords; a
       decoder that hears winds in bars 1–4 fails at once.
257. **The conductor's dynamics plan:** a phrase rises to its peak and relaxes at the cadence.
     - *a.* **A fitted arc.** Fit the phrase's loudness with a piecewise-quadratic curve whose peak position
       is free, and write hairpins from the fitted rise and fall.
     - *b.* **Peak on the tension.** Put the peak on the most dissonant chord (the diminished seventh or the
       Neapolitan), where many conductors shape it, rather than at a fixed point.
     - *c.* **Flat as the rival.** The opening is marked p; fit a flat line and an arc and keep the arc only
       if it beats the flat line by more than the spread between takes.
258. **The forte's entry as a structural event:** the spectrum broadens at once. Write ff for every
     instrument there.
     - *a.* **Onset of the forte by band flux.** Detect a rise of more than 10 dB in 2–5 kHz energy within 50
       ms and place the mark at the nearest bar line.
     - *b.* **f, as Mozart writes.** The symphony marks f here, not ff; write f per part and keep the measured
       level in `<sound dynamics>`, so the page reads like Mozart's.
     - *c.* **Staggered entries are data.** Check whether every family enters on the same frame; a bassoon or
       horn a few tens of ms late is a performance fact worth keeping.
259. **Cadences** (V–i with long notes) mark phrase ends and anchor the meter.
     - *a.* **Bass motion as detector.** A falling fifth or rising fourth in the bass onto a long note under a
       tonic chord marks a cadence; feed it to the beat tracker as an anchor.
     - *b.* **Half cadences count.** Phrases in this opening end on V as often as on i; include half cadences
       so the first phrase end is not missed.
     - *c.* **Downbeats from cadences.** Cadence arrivals land on strong beats in Classical style; use each
       found cadence to correct the meter phase where the tracker disagrees.
260. **Phrase-level tempo** from the beat tracker, written as tempo marks and ritardandos.
     - *a.* **Smoothed tempo curve.** Fit the beat times with a second-difference penalty and write a tempo
       change only where the smooth tempo moves more than 4 % for at least a bar.
     - *b.* **Ritardandos only at cadences.** In Classical style tempo yields mostly at phrase ends; allow
       ritardando marks only in a found phrase's last bar.
     - *c.* **Constant tempo as test.** Render with one tempo and with the fitted curve; keep the curve only
       where it lowers onset error and the Zimtohrli distance.
261. **Balance:** in a good performance the melody sits 3–6 dB over the accompaniment. Write
     dynamics as relations between the parts.
     - *a.* **Partial loudness.** Compute each part's partial loudness in the presence of the others (Moore
       and Glasberg's model) and fit the melody's margin rather than assuming 3–6 dB.
     - *b.* **Section sizes carry balance.** Ten to twelve first violins against six to eight violas make part
       of the balance structural; let pajupilli's section sizes carry it before changing marks.
     - *c.* **A conductor's trial.** Lower the accompaniment by 3 dB in a render; if the distance does not
       improve, the balance is right and the parts take equal marks.
262. **The melody followed through the tutti** by continuity, when it's masked.
     - *a.* **Kalman tracking.** Track the melody's pitch with a Kalman filter whose process noise is about a
       step; in masked frames the prediction carries the line and its variance grows.
     - *b.* **Look in the doublings.** In the tutti the flutes and oboes often double the tune; search 1–4
       kHz, where the strings mask less.
     - *c.* **Admit the gap.** Where the line cannot be followed, write the likely notes but mark them
       low-confidence so the fitter may drop them without cost.
263. **Auditory streaming:** a listener follows a line through masking by pitch proximity and timbre
     similarity. Fill a masked gap with the notes that keep the line plausible, then check them
     against the spectrum (the continuity illusion turned into a method).
     - *a.* **Bregman's cues, weighted.** Score candidate fills by pitch proximity, timbre distance (spectral
       centroid, MFCCs) and onset regularity, with weights learned on pajupilli renders with known masking.
     - *b.* **Test the fill by removal.** Render with and without the fill; an unchanged distance means the
       fill is harmless, a worse one means it is wrong.
     - *c.* **Masking threshold as a cap.** A filled note must stay under the louder parts' masking threshold
       where the spectrum shows nothing; cap its velocity there.
264. **Expectation:** a horn pedal that has started continues until the harmony changes.
     - *a.* **High self-transition.** Give a sustained-note state a self-transition near 1 that drops only at
       a chord change in the harmony latent.
     - *b.* **Natural horns' notes.** Horns in G and B♭ play mostly their open notes; restrict the horn's
       candidates to them in this piece.
     - *c.* **Check the decay.** A held horn has a near-constant spectrum; if its partials fall 20 dB within a
       half note, it was not held, whatever the harmony says.
265. **Cellos and basses in octaves:** transcribe the bass line once and give it to both, an octave
     apart.
     - *a.* **One line, two levels.** Fit the line once, then fit separate levels for cellos and contrabasses
       from roughly 60–120 Hz and 30–60 Hz.
     - *b.* **Where they part.** Mozart's cellos sometimes play without the basses in quiet passages; let the
       contrabass rest where 30–60 Hz is empty.
     - *c.* **The bass plays ahead.** pajupilli's double bass sounds early by its wave length (about 26 ms at
       E1); fit the shared onsets with that offset so the line does not drift.
266. **Violins I and II** in octaves, thirds or unison; the violas in thirds and sixths with the
     seconds.
     - *a.* **Interval by cross-correlation.** Correlate the two violin salience maps at lags of 0, 3, 4 and
       12 semitones per bar and keep the interval that explains most energy.
     - *b.* **Unison by spread.** Two sections in unison widen each partial and beat slowly; use partial
       bandwidth to tell a unison from a single section.
     - *c.* **The known opening.** Here the violins play the tune in octaves; a transcription with the seconds
       on the violas' eighths is a role error.
267. **The divided violas of the opening** as two voices in the viola part.
     - *a.* **Two peaks, no crossing.** Track the two strongest peaks under the violin line in about 140–600
       Hz as two viola voices with a no-crossing rule.
     - *b.* **Divisi in MusicXML.** Write one viola part with two voices and a "div." direction, so pajupilli
       can split the section in two halves.
     - *c.* **Half the players each.** Each divided voice has half the section; start each at −3 dB of the
       section's level instead of the full level.
268. **Typical bowings** (the slurred E♭–D pair) written once re-articulation shows them.
     - *a.* **Slurs from continuity.** Mark a slur where the pitch changes without an envelope dip over 3 dB
       and without the noise burst of a new bow stroke.
     - *b.* **Bowing by convention.** Players slur the sigh pair and detach the next note; write that wherever
       the motif appears unless the evidence contradicts it.
     - *c.* **Leave the rest to the planner.** Write slurs only where the evidence is clear and let
       pajupilli's bowing planner choose the rest.
269. **The motif as a template:** once the short-short-long shape is found, look for it at other
     pitch levels (sequences).
     - *a.* **Shape matching by DTW.** Run dynamic time warping on intervals and durations, not absolute
       pitches, to find the figure at any transposition.
     - *b.* **Rhythm first.** Match the eighth-eighth-quarter onset pattern on the onset function, then fit
       pitch; sequences are found even where pitch tracking fails.
     - *c.* **Search the step below first.** The sequences in this theme descend by step; search there before
       other levels.
270. **Score following with the found motif** to locate its repetitions.
     - *a.* **Audio-to-audio alignment.** Render the motif with pajupilli and align it to the recording with
       DTW over chroma to find its repetitions.
     - *b.* **Repetitions vote.** Instances of one motif should agree; take a median note set across them and
       refit the outliers.
     - *c.* **Follow across families.** A repetition may move to the winds or the bass; follow it into other
       parts instead of one.
271. **The exposition repeat** (in longer excerpts) transcribed jointly.
     - *a.* **Shared notes, free performance.** Tie the notes of both passes together but let tempo and
       dynamics differ between them.
     - *b.* **Two views of the room.** Two performances of one text give two estimates of the decay; fit the
       room once from both.
     - *c.* **Not in this excerpt.** The 22 s holds no repeat; keep the idea for longer files and skip it
       here.
272. **Cadential tutti chords followed by rests:** expect the silence.
     - *a.* **Rest by room slope.** After a cadential chord, a decay matching the room's own slope marks a
       rest.
     - *b.* **Rests measure the room.** The silence after a tutti chord is the cleanest RT60 measurement; feed
       it to section A.
     - *c.* **Longer than the meter.** A silence longer than the meter predicts is a fermata or a conductor's
       breath; write it as such.
273. **The tempo prior:** Molto allegro alla breve, a half note at about 100–120.
     - *a.* **Prior from recordings.** A Gaussian prior near 112 half notes per minute with a spread of about
       8, taken from timings of known recordings.
     - *b.* **Tempo octaves.** Penalise readings of 220–240 quarters per minute and resolve them to alla breve
       halves.
     - *c.* **Period performances.** Historically informed recordings run faster (half note 120 or more);
       don't let the prior push a fast reading back.
274. **Meter:** 2/2, with the melody entering on an upbeat over the violas' accompaniment.
     - *a.* **Meter from accent strength.** Pick the bar length whose downbeats carry the strongest onsets
       over the first 20 bars.
     - *b.* **The upbeat placed.** The tune starts with two eighths (E♭–D) before the bar line; put the bar
       line before the long D.
     - *c.* **The violas start bar 1.** The violas' eighths begin before the tune; their first onset is the
       first downbeat.
275. **Check the opening's texture against knowledge.** The violas' eighths come first, and the
     violins enter on the upbeat. Our transcription has contrabass and violin notes there and
     almost no violas, a sign of misassignment.
     - *a.* **A bar-by-family table.** List expected families per bar from what the opening is known to
       contain against what was found, and flag mismatches automatically.
     - *b.* **Viola timbre cue.** The viola has a weaker top and body resonances lower than a violin's; use a
       timbre score to separate violas from violins in 140–600 Hz.
     - *c.* **A reassignment test.** Move the first bars' contrabass and violin notes in the viola range to
       the violas and render; adopt it if it comes closer.
276. **The forte is the whole orchestra:** its level comes from instruments joining, not from
     velocity (the notes are at 127 already).
     - *a.* **Level by count.** Model the forte's level as the sum of the parts joining at their own velocity,
       and fit the count instead of the velocity.
     - *b.* **Velocity freed below.** If the forte is 127, the quiet bars belong lower (about 50–70); check
       that the fit uses that room rather than saturating.
     - *c.* **Test the joining.** Render the forte with only strings and with the full band; the level
       difference should match the recording's rise.
277. **The wind chords before the forte** (sustained dominant harmony) as long notes. This agrees
     with the longer flutes.
     - *a.* **Long windows for sustain.** Detect the wind chords with 500 ms windows where the string eighths
       average out and steady partials stand.
     - *b.* **Voicing of a dominant.** The winds hold a dominant chord; voice it as flutes, oboes and bassoons
       would (root and fifth low, third high).
     - *c.* **Breaths.** Wind players breathe; long notes end with a short gap; use it to tell them from a
       pedal through the room.
278. **The bass in the forte is strong** in every good performance: the bass gap is an error, not
     a reading.
     - *a.* **Bass energy budget.** Compute the expected 40–150 Hz energy for cellos, basses and bassoons at
       forte and compare with the transcription.
     - *b.* **Name the cause.** A gap comes from a missing contrabass octave, low-band room loss or
       pajupilli's bass calibration; test each.
     - *c.* **A floor.** Keep the bass no more than about 6 dB under the tune in the forte unless the evidence
       is strong.
279. **Register roles in a tutti:** low (cellos, basses, bassoons), middle (violas, horns), high
     (violins, flutes, oboes).
     - *a.* **A soft register prior.** Give each family a probability over pitch as a mixture, not hard bands,
       so a horn in the low register is allowed.
     - *b.* **Bassoons double the bass.** In the forte the bassoons often double the cellos; fit them as a
       doubling of the bass line.
     - *c.* **Horns by their brass.** Detect horns in the middle register by brassy partials between 1 and 3
       kHz in the forte.
280. **When the spectrum is ambiguous, choose what the composer would have written:** an
     orchestration prior P(instrument | register, texture, era) from a corpus.
     - *a.* **Prior as a posterior factor.** Multiply each candidate's acoustic likelihood by P(instrument |
       register, texture, era) and pick by the posterior; with flat acoustics the prior decides, with clear
       acoustics it barely matters.
     - *b.* **Back-off across eras.** Estimate the prior from Mozart where counts suffice and back off to
       Haydn and early Beethoven, then to any orchestral music, like Katz back-off in language models.
     - *c.* **Prior only within a margin.** Let the prior act only when two instruments' Zimtohrli distances
       differ by less than the spread between jittered takes, so it can never overrule a clear sound.
281. **Corpus statistics** from public-domain Classical symphonies (Haydn, Mozart and early
     Beethoven as kern, MusicXML or MIDI).
     - *a.* **Sources that exist.** music21's built-in corpus, KernScores (Humdrum) and the Mutopia project
       hold public-domain Classical scores; parse them with music21 into one note table with part names.
     - *b.* **MIDI with care.** Public MIDI files of symphonies often merge parts or mislabel programs; use
       only files whose track names map cleanly to instruments, and weight MusicXML and kern above them.
     - *c.* **Hold-out test.** Train on Haydn and Beethoven only and check that the prior still lowers the
       error on K. 550; if it helps only with Mozart inside, it is learning the piece.
282. **Spacing and doubling distributions** for chord voicings from the same corpus.
     - *a.* **Adjacent-interval model.** Model the interval between neighbouring voices: wide (often an octave
       or more) at the bottom, close (a third to a sixth) at the top, the Classical spacing rule as counts.
     - *b.* **Octave choice by spacing.** Where an octave error is possible (a viola note heard as a
       violin's), pick the octave whose spacing to the neighbours is most probable in the corpus.
     - *c.* **Doubling counts.** Classical voicings double the root most and the leading tone almost never; a
       transcription that doubles F♯ in a D-major dominant chord is suspect.
283. **Harmonic priors** from annotated corpora such as the ABC (Annotated Beethoven Corpus) and
     DCML corpora.
     - *a.* **DCML Mozart sonatas.** The DCML annotations of the Mozart piano sonatas give Roman numerals with
       keys and cadences; minor-key movements give the transitions this piece needs.
     - *b.* **When in Rome.** The When in Rome collection (Gotham and others) gathers Roman-numeral analyses
       from several sources in one format, including Classical repertoire.
     - *c.* **Symphonic gap.** Annotated corpora are mostly piano and quartet music; check whether symphonic
       harmonic rhythm (slower in the tutti) differs and scale the change rate if it does.
284. **Fairness:** priors come from many works, not from K. 550 itself (which is only for
     validation, 39).
     - *a.* **Exclude every movement.** Leave all four movements of K. 550 and its other editions out of every
       prior, not only this excerpt.
     - *b.* **Report both.** Report every result with and without the priors, so their share of an improvement
       is visible.
     - *c.* **Memorisation probe.** Ask the learned model to continue the first two bars; if it reproduces
       Mozart's next bars note for note, it has seen the piece.
285. **A critic for plausibility:** a symbolic music model scores the transcription bar by bar, and
     improbable bars are analysed again.
     - *a.* **Perplexity per bar.** Score each bar by a symbolic model's perplexity and re-analyse the worst
       10 % with a wider search.
     - *b.* **Rules before learning.** Use voice-leading and range rules as a cheap critic first; a learned
       critic only adds what the rules miss.
     - *c.* **A listener's critic.** Render the five worst-scored bars with pajupilli for the owner; one
       listen tells whether the critic flags real faults or mere surprises.
286. **Ask which instrument a sound "must" be** given the instruments known to play: the owner can
     give the instrumentation (488).
     - *a.* **A closed instrument set.** Fit only among the instruments given; this removes trumpets and
       timpani from consideration in K. 550, which has neither.
     - *b.* **With or without clarinets.** K. 550 exists in Mozart's two versions, with and without clarinets;
       the owner's answer settles whether a reed line in the forte can be a clarinet.
     - *c.* **Section sizes.** Ask also for the number of string players, since a chamber-sized section and a
       large modern one need different section spreads and balances.
287. **Phrase structure** in 4 + 4 bars, as a prior on cadences and dynamics.
     - *a.* **Cadence positions.** Put a prior on cadences at the end of bars 4 and 8 of a phrase, counted
       from the found first downbeat.
     - *b.* **Extensions and elisions.** Mozart extends and elides phrases; allow 4 + 6 and cadences that
       start the next phrase, with lower prior weight.
     - *c.* **Dynamics reset at boundaries.** At a phrase boundary the dynamic line may restart; let the level
       fit break its smoothness there and nowhere else.
288. **Answer and question:** the second phrase mirrors the first a step lower; transcribe them as a
     pair.
     - *a.* **Fit the pair with a shared shape.** Tie the two phrases' rhythm and contour and let only the
       transposition (one step down) and the ending differ.
     - *b.* **Endings free.** The answer ends differently (another cadence, another bass); keep the tie for
       the first three bars and let the last bar be fitted alone.
     - *c.* **Test the tie.** Render the tied fit and the two separate fits; the tie is right if its distance
       is no worse and its notes more musical.
289. **Dynamics written as Mozart writes them** (p, f, fp, sf, cresc.) and the performance's detail
     in `<sound dynamics>`.
     - *a.* **Quantise with hysteresis.** Map the fitted level line to marks with a hysteresis of about 4 dB
       so the marks don't flicker between p and mp.
     - *b.* **fp and sf from the attack.** Write fp or sf where the first 100 ms is several dB over the body,
       which the velocity split in pajupilli (attack versus body) can play back.
     - *c.* **Mozart's sparing marks.** K. 550 has few marks; write those few on the page and keep every
       measured nuance in `<sound dynamics>` and wedges.
290. **Listen for the mistakes a musician would never make:** parallel octaves between the outer
     voices of the accompaniment, the bass above the violas, the melody dropping out in the forte.
     Flag them.
     - *a.* **A linter.** Run voice-leading checks on the output as a linter with errors (bass above violas,
       melody missing in a tutti) and warnings (parallels).
     - *b.* **music21's checks.** music21's voiceLeading module tests parallel fifths and octaves between
       voice pairs; use it rather than new code.
     - *c.* **Rarity as severity.** Weight each flag by how rare the event is in the corpus, so a parallel
       octave between doubling parts (common) is not flagged like one between bass and tenor (rare).

## I. Music language models and learned priors (291–320)

291. **A symbolic language model as the prior,** to score candidate note sets (Sigtia, Benetos and
     Dixon 2014: an RNN prior over a PLCA acoustic model).
     - *a.* **Prior over pitch-class sets.** Score candidate chords per frame with a bag-of-pitches model (an
       n-gram over pitch-class sets), which is cheaper than an RNN and enough for harmonic plausibility.
     - *b.* **A transformer prior.** Replace the RNN with a pretrained symbolic transformer and use its token
       probabilities, combined with the acoustic score in log space.
     - *c.* **Measure the prior's weight.** Sweep the language-model weight from 0 to 1 and plot the Zimtohrli
       distance; the weight where it bottoms out says how much the prior helps.
292. **Infilling of masked regions** by the language model, then verification by the acoustic model
     (generate and test).
     - *a.* **Generate many, test all.** Sample 20 fills from the model for a masked region, render each, and
       keep the one with the lowest distance.
     - *b.* **Infilling with constraints.** Condition the infill on the found notes before and after and on
       the harmony latent, so the fill joins both ends.
     - *c.* **Masking test of the method.** Mask a well-heard bar on purpose and let the model refill it; if
       it does not recover the known notes, its fills elsewhere are not trustworthy.
293. **Beam search over note hypotheses** with acoustic plus language scores.
     - *a.* **Beam width by uncertainty.** Use a wide beam in masked tutti and a narrow one in clear
       strings-alone bars.
     - *b.* **Score with Zimtohrli at the end.** Prune the beam by acoustic plus language scores and rescore
       the final few with a rendered Zimtohrli distance.
     - *c.* **Diverse beam search.** Penalise near-duplicate hypotheses so the beam keeps different readings
       (an octave apart, another instrument) instead of tiny variants.
294. **Scale degrees of the current key** with chromatic allowance.
     - *a.* **Key from a profile.** Estimate the key per bar with Krumhansl–Schmuckler profiles and give scale
       degrees a higher prior than chromatic notes.
     - *b.* **Harmonic minor.** In G minor, F♯ and E♭ are normal; use the harmonic and melodic minor together,
       not the natural minor.
     - *c.* **Chromatic allowance by role.** Allow more chromatic notes in the melody and fewer in the bass,
       where Mozart's bass stays diatonic except at cadences.
295. **A language model per role:** melody, bass, accompaniment.
     - *a.* **Separate n-grams.** Train separate interval n-grams for melody, bass and accompaniment on corpus
       parts labelled by role.
     - *b.* **Shared model with a role token.** One model with a role token at the start; it shares harmony
       knowledge across roles while learning their habits.
     - *c.* **Role-model mismatch as a detector.** A note sequence that scores badly under its role's model
       but well under another's suggests a role misassignment.
296. **A rhythm language model** for Classical 2/2 (eighth patterns, dotted figures).
     - *a.* **Onset-pattern n-gram per bar.** Model each bar's onset pattern as a token (16 eighth slots in
       2/2) with n-gram counts from Classical symphonies.
     - *b.* **Syncopation penalty.** Penalise onsets on weak eighths without onsets on the strong ones, rare
       in this style.
     - *c.* **Dotted figures.** Let dotted quarter + eighth win over two equal quarters only with clear
       evidence of a late second onset.
297. **Performance MIDI to score** by a transformer (Beyer and Dai 2024), which outputs MusicXML, for
     the quantisation stage.
     - *a.* **Our onsets as its input.** Give the transformer our refined performance notes with the beat
       times we found, and compare its bar lines and durations with our own quantiser bar by bar.
     - *b.* **Rhythm only.** Take only its durations, ties and bar lines; keep our pitches, instruments and
       levels, which the acoustic fit knows better.
     - *c.* **Measured on renders.** Render a known Classical score with pajupilli, transcribe it, run the
       model, and count quantisation errors against the truth before trusting it on K. 550.
298. **Hierarchical audio-to-score decoding** (Zeng et al. 2024: bars, then notes) as the model for
     the bar structure.
     - *a.* **Bars as a frame for our search.** Fix the bar lines with the hierarchical decoder and run our
       note search inside each bar, which bounds the search and keeps errors from crossing bars.
     - *b.* **A cheaper bar decoder.** Decide bar boundaries from bar-length periodicity in chroma and onset
       energy (a self-similarity matrix), without a learned model.
     - *c.* **Disagreement as a test.** Where the decoder and the beat tracker disagree on a bar line, render
       both readings and keep the closer one.
299. **YourMT3+** (Chang et al. 2024) as a first pass with instrument programs, then refined by our
     analysis-by-synthesis.
     - *a.* **Program mapping.** Map YourMT3+'s General MIDI programs to pajupilli parts (for instance "string
       ensemble" to a section, split by register) and use the result only as a start.
     - *b.* **Refine in stages.** Refine pitch and timing first, then instruments, then levels, each stage
       judged by the Zimtohrli distance, so a gain can be traced to its stage.
     - *c.* **Measure our refinement.** Render YourMT3+'s raw output and our refined output with pajupilli in
       the same room; the gap between their distances is what our analysis by synthesis adds.
300. **MT3 or YourMT3+ probabilities as priors,** not hard notes.
     - *a.* **A log-prior term.** Add λ·log p from MT3's frame activations to the note score, with λ fitted on
       renders, so strong acoustic evidence still wins.
     - *b.* **Temperature for a reverberant input.** Soften the probabilities with a temperature above 1,
       since the model was trained on drier audio and will be overconfident on a 4 s room.
     - *c.* **Check calibration.** On pajupilli renders with known notes, plot MT3's probabilities against the
       true note frequency (a reliability diagram) and recalibrate with isotonic regression.
301. **Fine-tune YourMT3+ on pajupilli renders** of Classical scores in many rooms. Our forward model
     is good, and orchestral data are scarce (the 2025 AMT challenge notes the viola is sparse in
     MusicNet and URMP).
     - *a.* **Small, targeted fine-tune.** Fine-tune only on orchestral renders with violas, cellos and winds
       in Classical textures, about 50 hours, rather than on everything pajupilli can play.
     - *b.* **Mix real and rendered.** Interleave MusicNet and URMP batches with renders so the model does not
       learn pajupilli's sound as the only truth.
     - *c.* **Test the gap.** Evaluate the fine-tuned model on real recordings with ground truth (MusicNet's
       test pieces); if it improves on renders only, it learned the synthesizer.
302. **Augmentation:** rooms, section sizes, tempi, tunings (A = 415–466), chains and codecs.
     - *a.* **Rooms drawn, not listed.** Draw RT60 per band from a wide range (0.5–5 s), direct-to-reverberant
       ratio from −10 to +10 dB and pre-delay from 5 to 60 ms, rather than only pajupilli's named rooms, so
       the model meets rooms like this recording's.
     - *b.* **Historical pitch and temperament.** Draw A from 415 to 466 Hz and add slight unequal
       temperaments and string-section detune spreads of 5–15 cents, since a period band at A ≈ 430 differs
       from a modern one at 443.
     - *c.* **Ablate each augmentation.** Train with and without each kind (room, tuning, codec, section size)
       and test on real recordings; keep only what improves them, since augmentations can also teach the model
       noise.
303. **A small network from our picture domain to activations,** trained on pajupilli renders with
     their truth.
     - *a.* **A small CNN over our picture.** A few convolutional layers from our time-frequency picture to
       piano-roll activations per family, trained on renders with their note truth, small enough to train in
       an hour.
     - *b.* **Linear first.** Start with a linear map learned like NMF with fixed templates per instrument and
       pitch; add depth only where the linear map leaves systematic errors.
     - *c.* **Transfer test.** Score its activations on the K. 550 opening against the known notes of the
       first bars; a network that is good on renders and bad here shows the rendering gap.
304. **A learned residual corrector:** what our pipeline misses, learned on renders.
     - *a.* **Residual as a classifier.** Train a network that takes the recording's picture minus the render
       of our transcription and outputs missing and extra notes as probabilities.
     - *b.* **Error taxonomy first.** Before learning, count our pipeline's errors on renders by kind (octave,
       instrument, onset, missing in masking) and build the corrector only for the frequent ones.
     - *c.* **One correction pass, then re-fit.** Apply the corrector's top suggestions only, then run the
       acoustic fit again; a corrector that is right should lower the distance, which falsifies bad
       suggestions at once.
305. **Self-training on real recordings** with confidence filtering.
     - *a.* **Confidence by agreement.** Keep as pseudo-labels only notes that both the acoustic fit and the
       learned model agree on and whose render lowers the distance.
     - *b.* **Curriculum from dry to wet.** Self-train first on dry chamber recordings, then on reverberant
       orchestral ones, so the model is not trained early on its worst guesses.
     - *c.* **Drift watch.** Keep a fixed set of rendered test pieces and stop self-training when their error
       rises, a sign the model is learning its own mistakes.
306. **Contrastive timbre embeddings** per note, for the family.
     - *a.* **Triplet loss on note snippets.** Train an embedding with triplets (same instrument, other pitch,
       against another instrument, same pitch) on pajupilli renders, so pitch is factored out.
     - *b.* **Classical embeddings.** Compare with MFCC means and spectral-envelope features per note; if they
       separate the families nearly as well, the learned version is not needed.
     - *c.* **Room invariance.** Include the same note in several rooms as positive pairs, so the embedding
       ignores the room; test on notes in this recording's tails.
307. **An RT estimator network** (per band) trained on pajupilli renders in many rooms, for
     section A.
     - *a.* **Per-band regression.** Train a small network on pajupilli renders to predict RT60 in octave
       bands from 125 Hz to 8 kHz from decays after note ends.
     - *b.* **Blind estimators.** Compare with blind RT estimators from the ACE challenge (e.g.
       maximum-likelihood decay fits on free decays) before training anything.
     - *c.* **The held-note puzzle.** Train on cases where notes are held, since the recording falls ~25 dB/s
       during held notes; a network that sees only free decays may miss this.
308. **Neural dereverberation** trained on pajupilli dry/wet pairs, as an analysis view only.
     - *a.* **Dry/wet pairs from pajupilli.** Render the same notes with and without the church and train a
       mask-based network (U-Net style) to map wet to dry.
     - *b.* **Weighted prediction error.** Try WPE (Nakatani et al.), a classical dereverberation method, as a
       baseline.
     - *c.* **Analysis view only.** Use the dry view to find onsets and notes but never fit levels on it,
       since dereverberation artefacts change levels.
309. **Source separation** (strings, winds, bass) trained on synthetic orchestral data or
     score-informed (Tunturi et al. 2025), before transcription.
     - *a.* **Score-informed NMF.** Initialise NMF activations from the current transcription (zero where no
       note is written, as Ewert and Müller do) and templates from pajupilli notes; the families fall out as
       groups of components.
     - *b.* **Separate with pajupilli itself.** Render each family from the transcription and use the renders'
       share of each time-frequency bin as a Wiener-like mask on the recording, so the forward model is the
       separator.
     - *c.* **Measure separation on renders first.** Mix pajupilli renders of strings, winds and basses in the
       church, separate them, and report SDR per family; if violas leak into violins by more than a few dB,
       don't transcribe on the split.
310. **Separation and transcription in a loop:** transcribe, separate with that score, transcribe
     each part again (an EM-like alternation).
     - *a.* **Alternate to a fixed point.** Stop when the note set changes in fewer than 1 % of notes between
       rounds; log the distance per round to see whether it really falls.
     - *b.* **Soft masks, slow changes.** Use soft masks and let each round change at most a set number of
       notes per part, so an early error does not lock itself in by shaping its own mask.
     - *c.* **Start from different seeds.** Run the loop from two starting transcriptions (ours and
       YourMT3+'s); notes both runs end with are firm, differences mark local optima.
311. **The separation residual** (the recording minus the separated parts) to find missing notes.
     - *a.* **Residual by family band.** Compute the residual (recording minus the sum of separated parts) in
       each family's main band and list frames where it exceeds −15 dB of the mix as candidates.
     - *b.* **Residual against the rendered residual.** Compare the recording's residual with the residual of
       a pajupilli render pushed through the same separation; only the difference is a missing note, the rest
       is separation error.
     - *c.* **A musician's ear on the residual.** Listen to the residual of the first 10 s: a missing part is
       often obvious by ear (a held horn, a bassoon line) where it is hard to see.
312. **The speech-recognition shape:** an acoustic model, a language model, a lexicon of motifs and a
     decoder (WFST).
     - *a.* **WFST with motif lexicon.** Compose an acoustic model, a lexicon of motifs (the sigh pair, the
       eighth accompaniment, cadence formulae) and a harmony language model as WFSTs, decoded with OpenFst.
     - *b.* **Lattice rescoring.** Produce note lattices from the acoustic model and rescore with a bigger
       language model, as in speech recognition.
     - *c.* **Word error rate for notes.** Score with a note-level edit distance against a reference, like
       WER, to compare versions.
313. **Duration models per note value.**
     - *a.* **Log-normal durations per value.** Fit a log-normal distribution of performed durations per
       written value on the found notes; use it to quantise.
     - *b.* **Duration by articulation.** Staccato notes last about half their value, legato near full;
       condition the model on the articulation.
     - *c.* **Room lengthens notes.** In a 4 s room note ends are hidden; model the visible duration with an
       offset per band.
314. **Modulation detection** (to B♭ major for the second theme) for the language model.
     - *a.* **Key-finding windows.** Run key finding on 4-bar windows and flag a change when the best key
       differs for two windows.
     - *b.* **Pivot chords.** Detect pivot chords (G minor's III is B♭ major's I) as the modulation point.
     - *c.* **Not in this excerpt.** The second theme comes after bar 40; the 22 s excerpt stays in G minor,
       so keep modulation off here.
315. **A Roman-numeral language model** from Classical corpora.
     - *a.* **Inversions as tokens.** Train the n-gram on numerals with inversions (V6, i6/4) from DCML and
       When in Rome, so the model constrains the bass, which the audio shows best.
     - *b.* **Harmonic rhythm in the model.** Add the duration of each chord as part of the token (half bar,
       bar, two bars), since a correct chord at the wrong rate is still a wrong analysis.
     - *c.* **Cadences from its probabilities.** Use the model's probability of V–i or V–(end) at each bar to
       locate cadences, and compare them with the acoustic cadence detector (259).
316. **Counterpoint as soft constraints:** parallel fifths are rare, so prune strange inner voices.
     - *a.* **Weighted penalties by voice pair.** Penalise parallel fifths and octaves between independent
       voices only (violas against bass), not between doubling parts such as violins in octaves.
     - *b.* **Counterpoint as an exact check.** Run a counterpoint rule set after decoding and re-decode only
       bars that break a rule, instead of building rules into the search.
     - *c.* **Count them in Mozart first.** Count parallels between inner voices in a corpus of Mozart
       symphonies; if they are not as rare as assumed in orchestral tutti (doublings hide many), weaken the
       penalty.
317. **Pattern completion:** an accompaniment that holds for 8 bars probably holds through the masked
     beat.
     - *a.* **Pattern persistence prior.** Give the accompaniment's pattern state a self-transition near 0.95
       per bar, so a masked beat inherits the pattern unless evidence breaks it.
     - *b.* **Harmony moves the pattern.** Keep the rhythm through the masked beat but move its pitches with
       the harmony latent, as violists do when the chord changes under the same figure.
     - *c.* **Check by masking.** Mask a clear beat of the violas' eighths and let the completion fill it; if
       it fails to recover the known notes, don't use it where the masking is real.
318. **Phrase symmetry priors** (4-bar units).
     - *a.* **Grid of 4-bar units.** Score bar lines and cadences against a grid of 4-bar units with a soft
       penalty for offsets.
     - *b.* **Symmetry of content.** Compare the chroma of bars n and n+4 by a self-similarity matrix; strong
       diagonals show the phrase grid without a prior.
     - *c.* **Irregular phrases.** K. 550 has phrases that do not fit four bars; keep the prior weak (a
       tie-breaker) so it never forces a cadence.
319. **Bayesian model comparison of textures:** violins in octaves against in unison, by evidence.
     - *a.* **Evidence by rendering.** Render both texture hypotheses (octaves and unison), fit levels in
       each, and compare their best Zimtohrli distances; the gap acts as an approximate Bayes factor.
     - *b.* **BIC for complexity.** An octave texture has more notes; penalise by a BIC-like term so a richer
       texture wins only when it explains more.
     - *c.* **Players' habits.** Mozart's violins in K. 550's opening play in octaves; set the prior from that
       and let evidence overturn it.
320. **A learned prior over dynamics curves** per role and style, from expressive performance data.
     - *a.* **Curves from performance corpora.** Learn dynamics curves per role from expressive performance
       datasets such as the Vienna 4x22 piano corpus or the ASAP dataset, as a smoothness and shape prior.
     - *b.* **Gaussian-process prior.** Model each role's dynamic line as a Gaussian process with a length
       scale of a phrase and fit hyperparameters on renders and recordings.
     - *c.* **Ask the director.** pajupilli's director already plans lines; use its line as the prior for each
       role, which keeps the transcription consistent with what pajupilli plays.

## J. Levels and dynamics (321–350)

321. **Dynamics from brightness** (216) joined with level.
     - *a.* **Brightness-level pairs per instrument.** From pajupilli renders, tabulate spectral centroid
       against level per instrument and pitch; read velocity from the observed pair, which is robust to the
       room's gain.
     - *b.* **Bayesian fusion.** Treat level and brightness as two noisy measures of velocity with variances
       learned on renders and combine them by inverse-variance weighting.
     - *c.* **Brightness against the room.** The church darkens the tail more than the direct sound; measure
       brightness from the first 50–100 ms only, before the room's high-frequency loss dominates.
322. **Write lines, not note-by-note levels:** hairpins and marks per part (the owner's volume lines).
     - *a.* **Lines by a smoothing fit.** Fit a smooth curve per part (a spline with knots every half bar) to
       the note levels and write the curve as hairpins and marks.
     - *b.* **Director's line as the base.** Let pajupilli's volume lines play, then write only the departures
       the recording shows; the score stays short.
     - *c.* **Test lines against notes.** Render note-by-note levels and the line version; if the line is not
       worse by Zimtohrli, prefer it, as the owner's ear did.
323. **Fewer, meaningful marks:** a change in level is a mark, a gradual change a hairpin, a local one
     an accent.
     - *a.* **A change-point detector.** Find level change points with a penalised fit (PELT) and classify
       each: a step is a mark, a ramp a hairpin, a short bump an accent.
     - *b.* **Minimum mark count.** Choose the fewest marks that keep the distance within the take-to-take
       spread of the best fit.
     - *c.* **A player's reading.** Ask whether a player would understand the marks at sight: no mark changes
       inside a slur group, and no hairpin shorter than a beat.
324. **Relative dynamics:** balance between the parts written as their relation.
     - *a.* **Write ratios.** Write each part's level as an offset from the melody (in dB) and derive marks
       from those offsets.
     - *b.* **Anchor one part.** Fit the melody's level absolutely and all others relative to it, which
       removes one degree of freedom that the room would otherwise take.
     - *c.* **Balance as a conductor hears it.** Compare the balance with pajupilli's dynamics-are-relative
       logic; if the director rebalances anyway, write only what differs.
325. **Velocity 127 saturation as a diagnosis:** compare pajupilli's section ff with real orchestras.
     If pajupilli's range is narrow, report it.
     - *a.* **Measure the section's range.** Render the violin section at velocity 1 to 127 on a sustained D5
       and measure loudness; compare the range with published orchestral measurements (Meyer's "Acoustics and
       the Performance of Music" gives instrument dynamic ranges).
     - *b.* **Saturation map.** Plot how many fitted notes sit at 127 per part and per bar; clusters in the
       forte mean a ceiling problem, isolated ones mean misassignment.
     - *c.* **Report, don't fix here.** Write the finding with numbers to the owner as a pajupilli issue,
       since changing the instruments' range belongs to pajupilli, not to nuotintaja.
326. **Calibrate pajupilli's dynamic range:** a full orchestra spans 30–40 dB from pp to ff, a
     string section about 25 dB.
     - *a.* **Measure per family.** Measure pajupilli's pp–ff span for strings, woodwinds and horns
       separately; wind ranges are narrower (about 20–30 dB) than a full orchestra's.
     - *b.* **Loudness, not level.** Calibrate in sones or LUFS, since a ff string section brightens and
       sounds louder than its dB rise alone.
     - *c.* **A real reference.** Compare with a recording that has known pp and ff passages of the same
       orchestra, measured in the same room, to separate the room's effect from the players'.
327. **The arc on brightness** as well as on level.
     - *a.* **Spectral tilt arc.** Fit the phrase arc on spectral tilt (dB per octave from 500 Hz to 4 kHz) as
       well as level, and write it as a single shared shape.
     - *b.* **Brightness leads.** Players often brighten before they get louder; allow the brightness peak to
       precede the level peak by up to a beat.
     - *c.* **Check by rendering.** Render the arc with and without a brightness change; if Zimtohrli does not
       see it, the brightness arc is not worth writing.
328. **Forte by orchestration:** more instruments, not more velocity.
     - *a.* **Fit the count, freeze the velocity.** At the forte, add parts one family at a time (horns,
       bassoons, flutes, oboes) and keep the one whose render lowers the distance most, with velocities held
       at the piano passage's values plus a fixed f step.
     - *b.* **The low-mid rise as a clue.** If the forte's rise is largest in 150–600 Hz, horns and bassoons
       joining explain it better than louder strings; if it is largest above 2 kHz, brighter strings do.
     - *c.* **Keep a reserve.** Players keep strength back in a piano passage; fit the opening's strings well
       under 127 (about 50–70) so the forte has room by velocity as well as by numbers.
329. **Levels fitted in loudness** (48).
     - *a.* **Fit in a loudness model.** Fit levels on Moore and Glasberg's time-varying loudness (or
       Zwicker's) so that each band counts as the ear weighs it, not by raw energy.
     - *b.* **Use the judge's own scale.** Fit on Zimtohrli's internal loudness-like representation, so the
       level fit and the final judge agree on what "louder" means.
     - *c.* **Where dB and sones disagree.** Run a dB fit and a sone fit and list notes whose velocities
       differ by more than 15; those are the notes where perception matters and where to listen.
330. **The masked energy budget** (the owner's earlier idea): notes under masking get a loose prior.
     - *a.* **Prior width by masking depth.** Widen a note's level prior in proportion to how far its own
       excitation sits below the masking threshold of the others, so the fit doesn't chase noise.
     - *b.* **A hard budget per band.** A masked note may not add more than a set share (say 10 %) of its
       band's energy; bound its velocity there instead of letting the fit push it up to pay for the room.
     - *c.* **Drop test.** Drop each masked note in turn and re-render; if the distance does not change, give
       it a default level from its role and stop fitting it.
331. **Level priors by role:** the melody louder, the accompaniment softer.
     - *a.* **Offsets measured.** Measure the melody-to-accompaniment offset per bar in the recording where
       the parts are separable (strings alone) and use those numbers, not a fixed 3–6 dB, as the prior.
     - *b.* **Hierarchical prior.** Put a prior on the offset per role shared across bars, with each bar's
       offset drawn around it, so the role level is learned from all bars at once.
     - *c.* **Inversion as a signal.** Where the fitted accompaniment comes out louder than the melody,
       suspect the role assignment or the room before writing the dynamics.
332. **Level from the attack** (the first 100 ms of direct sound) rather than the sustain average,
     which the room dominates.
     - *a.* **Attack window by pitch.** Use an attack window scaled to the note's period count (about 20
       periods, at least 30 ms) rather than a fixed 100 ms, since low notes build slower.
     - *b.* **Onset slope as level.** Measure the rise rate in dB per ms at the onset, which depends on the
       bow or breath force and less on the room's tail.
     - *c.* **Bias check on renders.** Render notes at known velocities in the church and in a dry room; if
       the attack-level reading agrees across rooms within 1–2 dB, it is room-robust.
333. **Fit the direct sound** once the room is known (section A).
     - *a.* **Inverse filter the room.** Once the room's impulse response is estimated, deconvolve the
       recording in a regularised way and fit levels to the result.
     - *b.* **Fit dry renders through the room.** Instead of deconvolving, convolve dry renders with the
       estimated room and fit levels by least squares in the wet domain; it avoids inverse filter artefacts.
     - *c.* **Early part only.** Fit levels on the first 50 ms after each onset, where direct sound dominates,
       and leave the rest to the room model.
334. **Calibration in context:** render chords and divided lines and measure each note in its
     context, for a context-aware velocity table.
     - *a.* **A context table from renders.** Render common voicings (triads in close and open spacing,
       divided violas in thirds, octave doublings) and measure each note's apparent level in context against
       alone; tabulate the correction by interval and register.
     - *b.* **Partial loudness instead of a table.** Compute each note's partial loudness inside the chord
       with a masking model and use its ratio to the solo loudness as the correction, with no table to
       maintain.
     - *c.* **Falsify on the opening.** Apply the context correction to the violas' divided eighths and check
       whether the fitted viola velocities stop hitting the floor; if not, context isn't the cause.
335. **pajupilli's horn curve** (flat above velocity 64 in the middle keys; G4 at 96 is 4.7 dB louder
     than at 127): report and fix.
     - *a.* **Map the whole curve.** Render the horn at velocities 16–127 in steps of 8 on every key from F2
       to F5 and plot loudness, marking every key where the curve is flat or falls.
     - *b.* **Compare with real horns.** Compare the curve with Meyer's horn dynamic range figures and with
       real pp, mf and ff samples at G4; a real horn rises about 30 dB and brightens steadily.
     - *c.* **A render pair for the owner.** Render a G4 crescendo from 64 to 127 before and after a fix, and
       give it as an mpv line, since the owner's ear decides pajupilli changes.
336. **The whole vocabulary:** pp, p, mp, mf, f, ff, fp, sf, sfz, and `<sound dynamics>` for the
     exact level.
     - *a.* **Map levels to the full set.** Quantise the fitted line to the ten marks with thresholds from
       pajupilli's own velocity map, so that a written mark renders at the measured level.
     - *b.* **Exact level in the sound element.** Write the nearest mark and the exact value in `<sound
       dynamics>` (as a percent of the MusicXML default), so a notation program shows marks and pajupilli
       plays numbers.
     - *c.* **Restrict to Mozart's set.** Mozart uses p, f, fp, sf and cresc. in this movement; use only those
       on the page and keep mp, mf and sfz for the sound element.
337. **Smooth levels inside slurs.**
     - *a.* **Slur-level smoothness prior.** Penalise level differences between notes inside one slur by a
       second-difference cost, and allow jumps only at slur starts.
     - *b.* **Bow pressure inside a slur.** Inside a slur the bow speed changes slowly; model the level as one
       bow stroke's line (a linear ramp or arc) rather than independent notes.
     - *c.* **Except the sigh.** The slurred E♭–D pair falls on purpose; let the second note of a sigh be
       quieter by 2–4 dB despite the smoothness prior.
338. **Release dynamics** (MusicXML's `release-dynamics`), if pajupilli reads them.
     - *a.* **Check pajupilli's reader.** Grep src/musicxml.cc for release-dynamics before writing it; if
       pajupilli ignores it, the attribute is decoration only.
     - *b.* **Release from the tail.** Measure each note's decay right after its end in the direct sound
       (first 30 ms) to estimate release speed, separate from the room's tail.
     - *c.* **Release by style.** Classical string players taper phrase-end notes; write a soft release on
       phrase ends only and test whether it brings the after-end decay closer.
339. **Crescendo on a long note** written as a `<wedge>`, for pajupilli to shape.
     - *a.* **Wedge from a linear fit.** Fit a linear dB ramp on a held note's level after removing the room's
       contribution, and write a wedge if the slope exceeds about 3 dB over the note.
     - *b.* **Hold vs. room decay.** The recording falls ~25 dB/s under held notes; check whether this is a
       written diminuendo the players make, which a wedge would reproduce better than a lower level.
     - *c.* **pajupilli's long-note shaping.** pajupilli already shapes long notes (expand over a busy band,
       slight decrescendo over quiet); write a wedge only when the fitted shape departs from that default.
340. **Fit for the default playback:** write hairpins so that the director's lines (on by default)
     follow the written intent, and judge with pajupilli's defaults (what the owner hears on
     opening the file).
     - *a.* **Fit against the director's line.** Render with lines on, compute the difference between the line
       and the recording's level per part, and write hairpins only for the difference.
     - *b.* **Two-pass fit.** First fit with lines off to get the raw levels, then fit with lines on and
       compare; marks that are needed in both passes are the robust ones.
     - *c.* **Listen on the defaults.** Give the owner a render with pajupilli's defaults and the written
       marks as an mpv line; what he hears there is the final check.
341. **Per-part gain search** (balance) as the last step.
     - *a.* **Per-part gain by coordinate descent.** Search a gain per part in 0.5 dB steps one part at a
       time, with Zimtohrli as the cost, after notes and dynamics are fixed.
     - *b.* **Gain as a smooth function.** Allow a per-part gain that changes slowly over the excerpt (one
       value per 4 bars), for balance changes in the performance.
     - *c.* **Gain into the marks.** Fold the found gains back into the written dynamics if they exceed 3 dB,
       so the score shows balance as marks instead of hidden mixer gains.
342. **The chain fitted after the levels,** so that the chain's spectral tilt can't hide level
     errors.
     - *a.* **Block coordinate fit.** Fit levels with a flat chain, then the chain's EQ with levels fixed,
       then levels again once; stop when neither moves more than 0.5 dB.
     - *b.* **Bound the tilt.** Limit the chain to a tilt of about ±3 dB per octave and a few broad bands, so
       it cannot absorb a per-instrument brightness or level error.
     - *c.* **Joint fit with a flatness penalty.** Fit both at once with a penalty on the chain's distance
       from flat, and sweep the penalty weight to see which level estimates are stable.
343. **The compressor hypothesis tested** (27).
     - *a.* **Crest factor by passage.** Compare the crest factor (peak over RMS in 50 ms frames) in the piano
       opening and in the forte; a compressed chain shows a clearly lower crest in the forte.
     - *b.* **Fit a compressor model.** Add a feed-forward compressor (threshold, ratio, attack, release) to
       the chain and fit it; keep it only if the forte and the piano both fit better with one setting.
     - *c.* **Compressor and the held-note fall.** A compressor with a slow attack keeps lowering the gain for
       a while after each loud onset; test whether that explains part of the ~25 dB/s fall under held notes.
344. **Energy accounting by band:** each band's energy must be explained by some family. A lack
     points to the missing one.
     - *a.* **Band budget by NNLS.** Per band and frame, fit non-negative family contributions from rendered
       templates by NNLS; a band whose residual stays above −10 dB of its energy points to a missing family.
     - *b.* **The owner's masked-energy idea as a ledger.** Keep a ledger per band of explained, masked and
       unexplained energy across the excerpt, and report the unexplained share by family band.
     - *c.* **Which family by band.** Unexplained energy at 60–200 Hz points to basses or bassoons, at 300–800
       Hz to violas or horns, at 2–4 kHz to oboes or violin brightness; list candidates in that order.
345. **Headroom diagnosis:** many notes at 127 means something structural (the room, missing
     instruments, the calibration), not a level to push.
     - *a.* **Count 127s per cause.** For each note at 127, test three causes in turn (room too strong, a
       missing doubling, the calibration) by re-fitting with each fix and seeing which frees it.
     - *b.* **Raise the ceiling as a probe.** Allow a virtual velocity above 127 (a gain) in a diagnostic run;
       the size of the needed overshoot measures how big the structural error is.
     - *c.* **A musician's reading.** Real players in the opening play p; many notes at 127 in a piano passage
       is not a reading of the performance but a sign the model is wrong.
346. **Floor diagnosis:** notes at velocity 10 are probably misplaced or false. The C2 at 12 s was
     one.
     - *a.* **Floor notes listed.** List every note under velocity 20 with time, pitch, part and the distance
       change when it is removed; remove those whose removal does not hurt.
     - *b.* **Octave and instrument retry.** For each floor note, try it an octave up or down and on the
       neighbouring instrument; a floor note often belongs elsewhere at a normal level.
     - *c.* **A minimum by role.** Give each role a minimum plausible level (an accompaniment in p sits around
       velocity 40–50); notes forced far below are false.
347. **An automatic loop over floor and ceiling notes:** re-examine their time, pitch and
     instrument.
     - *a.* **Iterate to a stable set.** Loop: re-examine floor and ceiling notes, refit, repeat until the
       count of extreme notes stops falling, with a cap of 5 rounds.
     - *b.* **Priority by distance gain.** Re-examine notes in order of how much the distance would gain if
       they moved; stop when the gain falls under the take-to-take spread.
     - *c.* **Log every change.** Record each change (time, pitch, part, reason) so the owner can review them
       and the loop's choices can be checked against the score.
348. **Levels against the room's DRR:** a note far back reads quieter in the direct sound and
     louder in the tail.
     - *a.* **DRR per part from the onset.** Measure each part's ratio of the first 30 ms after an onset to
       the following 300 ms, compare with pajupilli renders at known distances, and correct the level reading
       by the part's distance.
     - *b.* **Seating as a prior.** Use a Classical seating (first and second violins on opposite sides,
       violas and cellos inside, winds behind the strings) to set each part's distance in pajupilli's room
       before fitting levels.
     - *c.* **The tail as a check.** A part placed too far back has too much tail and too little direct sound;
       if its fitted level rises while its after-end decay overshoots the recording's, move it forward
       instead.
349. **Dynamics against tempo:** forte passages are often played slightly faster. Read them together.
     - *a.* **Coupled curves.** Fit tempo and level curves together with a coupling term (tempo change per dB)
       that the data may set to zero.
     - *b.* **Measure before modelling.** Correlate local tempo with local loudness over the excerpt; with 20
       bars the estimate is weak, so pool across more recordings of K. 550 before using it as a prior.
     - *c.* **Rubato in Classical style.** Classical orchestras keep a steadier beat than Romantic ones; let
       the coupling be small and let the forte's tempo be fitted, not assumed faster.
350. **Accents relative to the line:** an accent is a level over the line, not an absolute level.
     - *a.* **Accent as a residual over the line.** Fit a smooth line per part first and write an accent only
       where a note's attack stands at least 3 dB over the line.
     - *b.* **Accent in the attack, not the body.** An accent is mostly a stronger attack; read it from the
       first 50–100 ms and play it with pajupilli's attack/body velocity split, keeping the body on the line.
     - *c.* **Metric accents unwritten.** Downbeat stress in 2/2 is the player's habit, not a mark; write only
       accents that stand over the expected metric stress (sf on a weak beat, say).

## K. The strings (351–375)

351. **Divisi as half the players per line,** in the fit and in the written part ("div.").
     - *a.* **Level step as the divisi test.** Fit each candidate divisi passage twice, once with the full
       section on one line and once with half on each, and keep the version with the lower Zimtohrli distance;
       a true split shows about a 3 dB drop per line with no loss of chorus width.
     - *b.* **Chorus width as the cue.** Estimate the spectral spread around each partial (the section's
       detune cloud): half the players gives a narrower, less beating partial, measurable as a lower partial
       bandwidth in cents over 200 ms windows.
     - *c.* **Where Mozart writes it.** The violas are divided from bar 1 in the K. 550 opening; use the
       written score as the prior for where "div." belongs, and accept divisi elsewhere only when both lines
       are heard for at least a bar.
352. **Section sizes per part** written for pajupilli.
     - *a.* **Sizes fitted as a level ratio.** Treat players per part as a free integer in the fit (e.g. 8-14
       violins I, 4-8 violas) and choose the set whose renders match the stems' levels and chorus beating
       best.
     - *b.* **Period orchestra sizes as the prior.** Start from known Classical layouts (roughly 6-6-4-4-2 or
       8-8-4-3-3 for a chamber-sized orchestra) and move away only when the level fit asks for more than 2 dB.
     - *c.* **Written as a direction, read back.** Write the sizes as a part-level `<direction>` text or a
       `<player>` count that pajupilli's reader maps to its section seats, then check the round trip renders
       the same number of seats.
353. **Violins I and II split by line,** not duplicated. The earlier test of two violin parts added
     seats; split the notes between them.
     - *a.* **Assign by voice leading.** Run a two-voice separation over the violin band (lowest-cost path for
       each line, as in voice-separation by pitch proximity) and give the upper line to violins I, the lower
       to II.
     - *b.* **Octave doubling in the melody.** In the opening the violins I and II play the melody an octave
       apart; detect the octave doubling by the 2:1 partial overlap and write both parts, not one part with
       octaves.
     - *c.* **Falsify the duplication cheaply.** Render one violin line with doubled seats and the split
       version, and compare their distance on the 5-10 s span of the melody; if the split loses, keep the
       doubled seats.
354. **Bow changes against slurs,** for the bowing marks.
     - *a.* **Bow changes from tiny level dips.** A bow change leaves a 10-30 ms dip and a short noise burst;
       detect these within a held tone and write a slur over every note between two changes.
     - *b.* **Slur by phrase, as a violinist would.** Group the melody's sigh figure (two eighths and a
       quarter) under one slur by default, as players bow Mozart's appoggiatura figures, and break it only
       when a dip is heard.
     - *c.* **Test on pajupilli's own bowings.** Render a passage with pajupilli's planned bowings, run the
       detector on the render, and measure how many of the known bow changes it finds before trusting it on
       the recording.
355. **Detached, legato and spiccato** classified from the envelope shape.
     - *a.* **Classify by attack and decay slopes.** Measure rise time (to -3 dB), sustain slope and release
       time per note; spiccato has a fast rise and a decay below 80 ms, legato no gap to the next note,
       detached a gap of 20-60 ms.
     - *b.* **A small learned classifier.** Train a logistic regression or small tree on envelope features
       from pajupilli renders with known articulations, then apply it to the stems with its confidence kept.
     - *c.* **Style prior from the period.** In a Molto allegro accompaniment of eighths, detached (on the
       string) is the expected default; ask for strong evidence before writing spiccato, since the reverberant
       room hides short gaps.
356. **Open strings ringing** sympathetically aren't notes.
     - *a.* **Sympathetic ring by harmonic relation.** A component exactly at an open string's pitch (G3, D4,
       A4, E5 at A = 459) that rises only when a note shares a partial with it is a sympathetic ring; drop it
       from the note list.
     - *b.* **Let pajupilli ring them.** pajupilli's strings already ring open strings; if a candidate note
       disappears from the residual after the render includes the ringing, it was never a note.
     - *c.* **Check by its envelope.** A sympathetic ring has no attack transient and starts within 20 ms of
       the exciting note; a played note has bow noise or a pluck; use this as the cheap test.
357. **Double stops against divisi:** the level and the line width tell them apart.
     - *a.* **Double stops are one player's two notes.** Same onset to within 5 ms and the same vibrato rate
       on both notes points to a double stop; divisi players start 20-50 ms apart and vibrate independently.
     - *b.* **Level against seat count.** A double stop on a full section keeps both notes at the section
       level; divisi halves each; compare each note's level to the part's level on nearby single notes.
     - *c.* **What the composer would write.** In K. 550's opening, divided violas are written as two lines;
       chords across three or four strings in a forte tutti are more likely double or triple stops, so choose
       by dynamic and context.
358. **Contrabass at sounding pitch** in the fit and written an octave up.
     - *a.* **Sub-bass band as the pitch evidence.** Fit contrabass notes against 30-100 Hz energy at sounding
       pitch (e.g. G1 near 51 Hz at A = 459), never letting the octave-up written value leak into the model.
     - *b.* **One transposition point in the writer.** Keep all internal data at sounding pitch and apply
       `<transpose><octave-change>-1</octave-change>` only in the MusicXML writer, so pajupilli and the fit
       see the same pitch.
     - *c.* **Round-trip test.** Write a known contrabass G1, read it with pajupilli's reader and confirm the
       render has its fundamental at 51 Hz, not 103 Hz.
359. **Cellos alone** at times (without the basses): the sub-octave energy shows it.
     - *a.* **Sub-octave energy ratio per bar.** Measure the energy ratio of the band an octave below the
       cello fundamental to the fundamental band, per bar; a drop of more than 10 dB means cellos alone.
     - *b.* **Fit both options.** Render each bass passage with and without contrabasses and let the two-sided
       level fit pick, so the decision is made by the judge rather than a threshold.
     - *c.* **Orchestration prior.** In Mozart the basses usually play with the cellos on one staff ("Basso");
       cellos alone are marked rare, so require evidence over at least two bars before splitting them.
360. **Vibrato** used to find long notes, not written.
     - *a.* **Frequency modulation tracking.** Track each partial's frequency with a phase vocoder and flag
       notes with a regular 5-7 Hz modulation lasting over 300 ms as long notes, even under reverberation.
     - *b.* **Vibrato as a note-continuity prior.** In the HMM or note inference, raise the probability of
       'note continues' while vibrato is steady, so a reverberant dip doesn't split a long note.
     - *c.* **Let pajupilli decide the vibrato.** Don't write vibrato at all; pajupilli's players place
       vibrato on long notes by its own rules, so only the duration needs to be right.
361. **Pizzicato and arco** switched by the decay type.
     - *a.* **Decay slope as the switch.** Pizzicato falls 20-40 dB/s with no sustain; arco holds or falls
       slowly; fit an exponential to the first 300 ms after each onset and threshold the slope.
     - *b.* **Spectral onset shape.** Pizzicato has a broadband click and a quickly narrowing spectrum; arco
       builds high partials over 30-80 ms; use the onset's spectral centroid trajectory.
     - *c.* **Check the whole passage, not notes.** Players switch pizz./arco for passages, not single notes;
       smooth the per-note decision with a two-state HMM with a high self-transition probability.
362. **Measured tremolo** (repeated sixteenths) against unmeasured tremolo.
     - *a.* **Count the strokes.** Measured tremolo shows strokes locked to the beat grid (four per eighth,
       say); unmeasured tremolo shows a free 10-15 Hz rate; compare the modulation period to the beat
       subdivisions.
     - *b.* **Written forms.** Write measured tremolo with `<tremolo type="single">` slashes on the main note
       rather than as dozens of sixteenths; pajupilli must read it back as the same strokes.
     - *c.* **Look for it in the forte.** In K. 550 the forte's string figures are the likely place; test the
       detector on the opening's eighths first, where it must say 'not tremolo'.
363. **Bariolage and string crossings** in the accompaniment, read as patterns.
     - *a.* **Pitch-pattern periodicity.** Find repeating pitch cycles (e.g. a two- or four-note figure) by
       autocorrelating the pitch sequence; a stable cycle is written once and repeated, not re-detected.
     - *b.* **Pattern templates.** Keep a small set of accompaniment templates (repeated eighths, Alberti-like
       broken chords, bariolage on two strings) and fit their transpositions per bar.
     - *c.* **Bow logic as a constraint.** A string crossing figure alternates strings with each bow stroke;
       use playable fingering (adjacent strings, one position) to reject patterns no violist would play.
364. **The violas' eighths** read from amplitude modulation on the beat grid.
     - *a.* **Comb filter on the eighth rate.** Filter the viola band's envelope with a comb tuned to the
       eighth period from the tempo tracker; each eighth's amplitude then gives its onset and level.
     - *b.* **Phase-locked onsets.** Fit a sinusoid at the eighth rate to the envelope over 2 s windows; the
       phase gives the timing, the modulation depth how detached the eighths are.
     - *c.* **Read as the violists play them.** The violas repeat eighths on one chord for whole bars; read a
       bar's eight eighths at once, and look for pitch changes only where the harmony moves.
365. **Bow noise** as onset evidence.
     - *a.* **Noise above the partials.** Bow noise sits between harmonics above 4 kHz; measure the
       inter-harmonic energy in the first 30 ms after a candidate onset as evidence for a new stroke.
     - *b.* **Learned noise template.** Take pajupilli's bow-landing noise spectrum and correlate it with the
       recording's 3-8 kHz band to score onsets.
     - *c.* **Low strings first.** Bow noise is most useful for cellos and basses whose tonal attack is slow;
       give it a high weight there and a low weight for violins, where the tonal onset is quick.
366. **Mutes** from a darker, narrower spectrum (not here).
     - *a.* **Spectral tilt test.** Mutes drop the 2-4 kHz body resonances by several dB; compare the measured
       tilt per section to pajupilli's unmuted render and flag only drops over 4 dB.
     - *b.* **Write `con sord.` only with a score cue.** Since K. 550's opening has no mutes, set a strong
       prior against them and require the whole section to darken at once before writing it.
     - *c.* **Use it as a sanity check.** If the fit pushes all strings toward a darker spectrum, suspect the
       room model or the recording's EQ before mutes.
367. **Onsets spread over the players** (129) used to find section entries.
     - *a.* **Spread width as an entry signal.** Compute the onset spread (first to last player, 20-50 ms) per
       note; a wide spread after silence marks a section entry, a narrow one a continuing line.
     - *b.* **Mixture model of player onsets.** Model the onset envelope as a sum of a few Gaussians around
       one mean; the fitted variance tells section from solo and the mean gives the written time.
     - *c.* **The upbeat entry.** Use the violins' entry on the upbeat in the opening as the test case: its
       spread should be wide and its mean slightly late against the violas' grid.
368. **Templates from section renders,** not single players.
     - *a.* **Templates by seat count.** Render each pitch with 1, 4 and 8 seats and pick the template whose
       spectral spread matches; one-player templates are too clean for section stems.
     - *b.* **Adapt templates to the recording.** Start from section renders and update each template by NMF
       (Lee and Seung's multiplicative updates) on the recording's solo passages, so they take the hall's
       colour.
     - *c.* **Check against single players.** Compare the fit with single-player and section templates on the
       viola stem; if the section template doesn't lower the distance, the seat chorus isn't what limits the
       fit.
369. **The slow attack of the low strings:** latency compensation per key (142).
     - *a.* **Per-key latency table.** Measure each pitch's render onset delay (when the level reaches -6 dB
       of its peak) and shift notes earlier by that much before writing; store as a table by key and dynamic.
     - *b.* **Latency as a fitted parameter.** Fit one latency per part and register (low, mid, high) jointly
       with the notes, so the data says how much the low strings lag.
     - *c.* **Musician's angle: basses play ahead.** Bassists play slightly ahead of the beat to sound on it;
       pajupilli already shifts the double bass early (26 ms at E1); avoid double compensation.
370. **Low string onsets from the upper harmonics** (118).
     - *a.* **Harmonic onset template.** Detect low onsets in the 3rd-8th harmonic band, which reaches full
       level 30-80 ms sooner than the fundamental, and back-project to the fundamental's start.
     - *b.* **Combined evidence.** Fuse fundamental and harmonic-band onset times by a weighted mean, with
       weights from each band's signal-to-reverberation ratio.
     - *c.* **Test on the basses' first notes.** Compare the harmonic-timed onset with the bow-noise-timed one
       on the basses' first notes; a gap over 20 ms says one of them is wrong.
371. **The 16-foot doubling:** the contrabasses usually double the cellos an octave below.
     - *a.* **Doubling as default.** Write the basses on the cello line an octave below unless the sub-octave
       evidence (359) says otherwise, which matches the single "Basso" staff of the period.
     - *b.* **Fit the octave offset.** For each bass note test cello alone, cello + contrabass an octave down,
       and contrabass at the same octave (when the range doesn't allow), keeping the best fit.
     - *c.* **Range folding.** Where the cello line drops below the contrabass's low E1 (or C1 with
       extension), the bass plays at unison or an octave higher; apply the period practice of folding up.
372. **Harmonics (flageolet)** recognised by their pure spectrum, if they occur.
     - *a.* **Pure spectrum test.** A flageolet has a near-sinusoidal spectrum with weak 2nd and 3rd partials;
       measure the harmonic-to-fundamental ratio and flag values 15 dB below the normal string.
     - *b.* **Write them with `<harmonic>`.** When found, write `<technical><harmonic/>` with the sounding
       pitch, and check that pajupilli plays them, or fall back to a quiet flute-like note.
     - *c.* **Likely absent here.** Mozart's symphonies hardly use string harmonics; use the detector as a
       check that flags a wrong instrument (a flute note read as a violin) rather than a harmonic.
373. **The string played on** changes the timbre (the G string is darker) but not the instrument:
     don't assign it elsewhere.
     - *a.* **Timbre variance inside one part.** Allow a per-note timbre shift (spectral tilt within ±4 dB)
       inside the violin template set, so darker G-string notes aren't moved to the violas.
     - *b.* **String choice as a written mark.** When the low register stays on one string over a phrase,
       write "sul G" (pajupilli reads sul G/sul D as one-string phrases) instead of reassigning.
     - *c.* **Test reassignment rate.** Count notes moved between violins and violas in the G3-D4 range before
       and after the rule; a drop with no loss in distance confirms it.
374. **No violin notes under G3, no viola under C3:** reassign.
     - *a.* **Hard range constraints.** Make the instruments' ranges hard limits in the assignment (violin G3,
       viola C3, cello C2, contrabass E1 sounding) so no fit can place an impossible note.
     - *b.* **Soft ranges for the edges.** Penalise notes within a fourth of the lowest string, since
       composers rarely write there for long; allow them with evidence.
     - *c.* **Pitch-standard care.** At A = 459 the open G of the violin is near 204 Hz, not 196 Hz; check the
       range limits in hertz against the measured reference pitch.
375. **Viola against violin** in the G3–D5 overlap, by a lower formant and by stereo position.
     - *a.* **Formant-based classifier.** Compute the spectral envelope (cepstral smoothing) and test energy
       near the viola's lower body resonance (~230-300 Hz) against the violin's (~280-450 Hz).
     - *b.* **Stereo position prior.** In a classical seating violins I sit left, violas centre-right; use the
       per-band inter-channel level difference as a soft cue, weighted by direct-to-reverberant ratio.
     - *c.* **What the part is doing.** In K. 550 the violas carry the eighths and the violins the melody; a
       note that continues the eighth pattern belongs to the violas whatever its register.

## L. Winds and brass (376–395)

376. **Natural horn series** (210).
     - *a.* **Restrict pitches to the series.** Allow horn notes only on the harmonic series of B♭ alto and G
       (partials 2-12 in practice), and treat others as another instrument or a wrong pitch.
     - *b.* **Hand-stopped notes allowed but costly.** Allow notes between partials with a penalty and a
       darker template, as hand-horn players did.
     - *c.* **Partial pitch is not tempered.** The 7th and 11th partials are out of tune with equal
       temperament; fit horn pitches to the series in cents, not to the nearest tempered note.
377. **Stopped horn notes** recognised by their muffled, buzzy timbre (rare in Mozart's symphonies).
     - *a.* **Brassy edge test.** Stopped notes have a raised 3-6 kHz band and a weaker fundamental; flag
       notes with that shape and a pitch off the open series.
     - *b.* **Write `+` on the note.** Mark found stopped notes with `<technical><stopped/>`; check
       pajupilli's horn can play them darker, or else skip the mark.
     - *c.* **Expect none.** With the horns in two crooks in K. 550, most needed notes are open; use the
       detector only as a warning that a pitch was read off the series.
378. **The Classical flute's range and timbre,** brighter and lighter than the modern one.
     - *a.* **A one-keyed flute template.** Render flute templates with weaker upper partials and a softer low
       register, and compare to the recording's flute notes in the forte.
     - *b.* **Range limits from the period.** Restrict the Classical flute to about D4-A6; a note above that
       is likely a violin harmonic or a piccolo-like artefact.
     - *c.* **Listen for the breath.** The wooden flute's breath noise is more audible; use the 4-8 kHz noise
       share as a cue for flute notes over oboe in the same register.
379. **The oboes in thirds and sixths** as a pair.
     - *a.* **Pair constraint in the fit.** Fit the two oboes as one pair with intervals mostly thirds and
       sixths; penalise seconds and sevenths between them.
     - *b.* **Difference tones as evidence.** Two oboes in thirds give an audible combination tone; its pitch
       confirms both notes.
     - *c.* **Unison test.** Where one line is heard but it's 3 dB louder than a solo oboe, write "a2" instead
       of inventing a second line.
380. **Bassoons doubling the bass** (221).
     - *a.* **Formant excess on bass notes.** Look for energy near the bassoon's 500 Hz formant above what the
       cellos explain; it marks the bassoons doubling.
     - *b.* **Fit with and without.** Render each bass line with and without bassoon and compare the distance
       per bar.
     - *c.* **Mozart's habit.** Mozart often has bassoons with the basses in tutti and free in quieter music;
       use the dynamics as the prior.
381. **Sustained wind chords** under the strings' melody.
     - *a.* **Long-template fit.** Fit held wind chords with notes lasting whole bars; the slow template fit
       is more robust under the strings' quicker notes.
     - *b.* **Spectral stability as evidence.** A partial steady within 5 cents and 1 dB over a bar is a wind
       chord, not a string line.
     - *c.* **Where they enter.** In K. 550 the winds enter with held notes before the forte; check those bars
       first as the test.
382. **Breath onsets** (208).
     - *a.* **Breath noise template.** Detect the 2-8 kHz noise burst before a wind tone's partials grow, with
       a template from pajupilli's wind renders.
     - *b.* **Breath as phrase boundary.** Wind players breathe at phrase ends; use a breath gap of 100-300 ms
       as evidence for a phrase end, not just an onset.
     - *c.* **Only where audible.** In a reverberant room the breath is buried in tutti; weight the cue by
       local signal-to-noise and use it mostly in the quiet bars.
383. **Wind slurs** from no re-articulation.
     - *a.* **No onset, new pitch.** A pitch change without a level dip or noise burst is a slur; write
       `<slur>` over those notes.
     - *b.* **HMM for slur groups.** Model each note as slurred or tongued with emission from the dip depth
       and noise; decode the groups with Viterbi.
     - *c.* **Mozart's slur patterns.** Woodwind slurs usually cover two or four notes in Classical style; use
       that as a prior for group lengths.
384. **Wind note ends read per instrument** (125): the flutes held longer, the horns not.
     - *a.* **Per-instrument release model.** Fit release time constants per instrument from solo moments; use
       them when reading note ends.
     - *b.* **Release as a written duration.** Write the flutes' held notes to the next beat; let the horns
       end a little shorter.
     - *c.* **Test by distance.** Compare the fit with one shared end rule and with per-instrument rules on
       the wind entries.
385. **Flute vibrato** detected.
     - *a.* **Frequency and amplitude modulation.** Flute vibrato is largely amplitude modulation; detect
       4-6 Hz AM with weak FM.
     - *b.* **Don't write it.** Classical flutes used vibrato sparingly; leave it to pajupilli's rules unless
       it's clear and long.
     - *c.* **Use it to find the flute.** A note with AM-dominant vibrato in the 500-2000 Hz range is more
       likely a flute than a violin.
386. **Wind entries on downbeats** with held notes, as a prior.
     - *a.* **Metric prior in the onset model.** Raise the onset prior for winds on downbeats and half bars;
       lower it elsewhere.
     - *b.* **Learn the prior from the score.** Count where the winds start in K. 550 and similar Classical
       scores, and use those frequencies.
     - *c.* **Test its effect.** Run the fit with and without the prior and check that no true off-beat wind
       entries are lost.
387. **1st and 2nd players in one staff** with "a2" where in unison.
     - *a.* **Unison detection.** When both players' lines are on one pitch, write one note with "a2"; when
       they split, write two voices.
     - *b.* **Voice count by level.** A single line louder than one player by 2-3 dB with beating is two
       players; a single player has no beating.
     - *c.* **What the score does.** Check against Mozart's scores, which write pairs on one staff with stems
       up and down.
388. **The level of a2** (+3 dB with beating).
     - *a.* **Beating rate as the second measure.** Besides the +3 dB, measure the slow amplitude beating of
       each partial (0.3-3 Hz from a few cents of mistuning between the two players); a level rise without
       beating is more likely a louder single player.
     - *b.* **Let pajupilli make the a2.** Write a2 as two seats in pajupilli with their own small detunings
       and onset offsets, so the level and beating come from the model instead of a fixed +3 dB in the fit.
     - *c.* **Calibrate on the oboes.** Render one oboe and an oboe pair at the same velocity, measure the
       difference in pajupilli's room (it may be 2-4 dB with partial cancellation), and use that number
       instead of the textbook 3 dB.
389. **The symphony's version** with or without clarinets (223).
     - *a.* **Odd-harmonic test in the low winds.** A clarinet below about G4 has weak 2nd and 4th partials;
       look for odd-heavy spectra in the held wind chords that the oboes and bassoons can't explain.
     - *b.* **Render both and let the judge choose.** Render the opening with the first version's winds and
       with the second version's clarinets (and the re-written oboe parts), and keep the version with the
       lower Zimtohrli distance over the wind bars.
     - *c.* **The oboe parts tell it.** In the clarinet version Mozart moved some oboe notes to the clarinets;
       test which oboe lines are present in the recording, a cheaper question than detecting clarinet timbre.
390. **Winds further back** (230).
     - *a.* **Direct-to-reverberant per section.** Estimate the direct share per stem from onset sharpness
       (early 50 ms energy over late energy) and fit the winds a few dB lower than the strings.
     - *b.* **Stage depth in pajupilli.** Place the wind seats 3-5 m behind the strings in pajupilli's stage,
       so the distance comes from the room render and the fit doesn't turn wind notes down to compensate.
     - *c.* **Test by arrival time.** Wind onsets should arrive a few milliseconds after strings struck
       together (sound travels about 3 ms per metre); measure the lag on tutti chords in the forte.
391. **Just intonation in wind chords** is no reason for extra notes.
     - *a.* **Cents tolerance per chord tone.** Allow up to 15 cents of deviation on chord thirds and sevenths
       (a just third is 14 cents below tempered) before any new note is considered.
     - *b.* **Fit the chord's tuning, not more notes.** Give each held wind chord a tuning offset per note in
       the fit; only add a note if the residual stays above -20 dB after tuning is fitted.
     - *c.* **Beating as a sign of correctness.** Players tune chords until the beating stops; a low beat rate
       between partials says the chord is complete and in tune, so extra peaks nearby are side lobes or room.
392. **The horn's partial pattern:** strong 2nd–5th harmonics and a dark formant.
     - *a.* **Template from the harmonic series.** Build a horn template with strong 2nd-5th harmonics and a
       steep fall above about 1.5 kHz at piano, widening in the forte.
     - *b.* **Separate horn from bassoon.** Horn and bassoon share the 100-500 Hz range; the horn's formant
       sits lower and its upper partials fall faster, so test the 1-3 kHz share to tell them apart.
     - *c.* **Learn from the held horn notes.** The horns in K. 550 hold long notes in the opening; fit the
       template on those, where no other wind plays the same pitch.
393. **Brass brightness rising in the forte** as a dynamics cue (244).
     - *a.* **Brightness as a regression feature.** Regress written dynamic (p, mf, f) on spectral centroid
       and the 2-5 kHz share of brass notes, calibrated on pajupilli renders at several velocities.
     - *b.* **Fit velocity to brightness, not to level.** In the forte, choose the horn velocity whose render
       matches the recording's brightness, and let the level follow; the room's excess can't move brightness
       much.
     - *c.* **A conductor's check.** The forte in K. 550 is a tutti where horns are written f; the dynamics
       read must jump there, and a missing jump shows the cue failing.
394. **Wind releases as the room's probes** (21).
     - *a.* **Decay slope after wind ends.** Measure the decay in the 80 ms-1 s after each clean wind release,
       per octave band, and average over releases as a reverberation estimate.
     - *b.* **Fit the room by Schroeder integration.** Apply Schroeder backward integration to the wind
       release segments and fit an EDT and T20 per band, then pick the pajupilli room or reverb scale that
       matches.
     - *c.* **Compare with string releases.** If strings' ends decay slower than the winds' in the same band,
       the difference is string ringing, not room; this separates the two in the 25 against 6 dB/s gap.
395. **Solo wind moments** used to learn the recording's oboe, flute and horn.
     - *a.* **Templates from solo moments.** Find bars where one wind sounds alone (or nearly) and learn its
       spectral template there, for the oboe, flute and horn.
     - *b.* **Adapt pajupilli to the recording.** Use the solo templates to adjust pajupilli's wind colour (a
       per-band EQ on the stem) so renders match the recording's instruments.
     - *c.* **Hold out a moment for testing.** Keep one solo moment out of the learning and check the template
       there; if the distance doesn't drop, the solo moments aren't really solo.

## M. Rhythm and the written score (396–425)

396. **A modern beat tracker** (Beat This! 2024, madmom) on the recording, fused with our onsets.
     - *a.* **Fuse by a joint likelihood.** Combine the tracker's beat activation and our onset strength in
       one dynamic Bayesian network (as in madmom's DBN beat tracker) instead of choosing one.
     - *b.* **Run several trackers.** Run Beat This! and madmom's RNN and keep beats where they agree within
       30 ms; disagreements mark doubtful spans.
     - *c.* **Test against tapping.** Tap the beat along the 22 s by hand once, and measure each tracker's
       F-measure (70 ms window) against it.
397. **Downbeats and the meter** (2/2) from the tracker and the harmony changes.
     - *a.* **Harmonic change positions.** Compute a chroma novelty curve and give downbeats where chords
       change most often; in K. 550 the harmony changes every bar or two.
     - *b.* **Meter from the beat pattern.** Find the bar length by testing 2, 3, 4 beats per bar and choosing
       the one with the highest downbeat autocorrelation.
     - *c.* **Alla breve as the conductor beats it.** Mozart writes alla breve; the conductor beats two to the
       bar, so count half notes as beats, not quarters.
398. **A tempo map** in the MusicXML (`<sound tempo>` per bar or beat).
     - *a.* **Tempo per beat from the tracker.** Write `<sound tempo>` at every half-note beat from the
       tracked beat times, smoothed by a three-beat median so single mis-tracked beats don't jump the tempo.
     - *b.* **A smooth tempo curve.** Fit a cubic smoothing spline to beat times against beat index and write
       its slope as the tempo per bar; this keeps the score readable and pajupilli's render within 20 ms.
     - *c.* **One tempo plus corrections.** Write one "Molto allegro" tempo at the start and add `<sound
       tempo>` only where the local tempo departs by more than 3 %; a conductor's steady tempo needs few
       marks.
399. **Bayesian quantisation** (Cemgil; Nakamura's HMMs): the simplest rhythm that explains the onsets.
     - *a.* **Viterbi over a grid HMM.** Model the score position as hidden states on a grid of 1/12 of a
       beat, with onsets as noisy observations (about 20 ms deviation), and decode the most likely rhythm.
     - *b.* **Prior from Classical rhythms.** Learn the transition probabilities of note values from a corpus
       of Classical scores (Mozart and Haydn symphonies in MusicXML), so dotted and eighth figures are cheap
       and odd tuplets costly.
     - *c.* **Score check on known bars.** Quantise the violins' melody (eighth-eighth-quarter sighs from the
       upbeat) and count rhythm errors against the K. 550 score; the method must get these right first.
400. **Tuplets only on evidence.**
     - *a.* **Model comparison by BIC.** Accept a triplet only when it lowers the timing residual enough to
       pay for its extra parameter, measured by a Bayesian information criterion over the bar.
     - *b.* **Duple prior for this movement.** Mozart's K. 550 opening has no triplets; give tuplets a prior
       of about 1 in 100 notes so only clear evidence over a whole beat can create one.
     - *c.* **Show the near-misses.** When a triplet nearly wins, keep the duple reading and attach a text
       direction "3?" so a human can decide.
401. **Note values tied over barlines** correctly.
     - *a.* **Split at barlines in the writer.** Cut every note at each barline it crosses and join the pieces
       with `<tie>` and `<tied>`, so durations stay exact in divisions.
     - *b.* **Split at beats in alla breve too.** Follow engraving rules: in 2/2, notes crossing the half-bar
       are split unless they start on a beat and fit in it, as Gould's "Behind Bars" describes.
     - *c.* **Round trip check.** Read the written score back and confirm tied notes sound as one note in
       pajupilli (no re-attack at the barline).
402. **Real note values instead of the 1/48 s grid at tempo 60.** The writer is time-literal today. A
     score with eighths and quarters in real bars is the step from a piano roll to sheet music.
     - *a.* **Quantise against the tempo map.** Map each onset and offset to score time through the tempo map,
       then round to the nearest note value with the Bayesian quantiser (399).
     - *b.* **Two outputs, one source.** Keep the time-literal notes as the performance and derive the clean
       score from them; neither is lost, and both can be judged.
     - *c.* **Test on the violas.** The violas' eighths should come out as eight eighths a bar with no ties;
       any other result points to a tempo map error, not a rhythm.
403. **Barlines at the real bars.**
     - *a.* **Barlines from the downbeat tracker.** Place each barline at a tracked downbeat and let note
       values fill the bars; bars of the wrong length show a tracking error.
     - *b.* **Bar length enforced.** Constrain every bar to two half notes; if the notes don't fit, the
       quantiser must rethink the bar rather than write a 5/4 bar.
     - *c.* **Check the forte arrives on bar 1 of a phrase.** The K. 550 forte starts on a downbeat; if it
       doesn't in our score, the barlines are shifted by a beat.
404. **The anacrusis** handled.
     - *a.* **Pickup bar of the right length.** Write the first bar as an incomplete measure
       (`implicit="yes"`) holding only the upbeat.
     - *b.* **Find the upbeat from the melody.** The violins enter before the first downbeat; the first strong
       harmonic change marks bar 1, and what comes before is the anacrusis.
     - *c.* **Mozart's actual start.** In K. 550 the violas start on the downbeat and the melody enters on the
       upbeat to bar 2 (the first bar is accompaniment alone); test whether the reader finds the violas' bar
       as bar 1 instead of inventing a pickup.
405. **Proper rests.**
     - *a.* **Rests from gaps in score time.** Fill every gap between notes in a voice with rests of standard
       values, split at beat boundaries.
     - *b.* **Whole-bar rests.** Write a full-bar rest as `<rest measure="yes"/>` and combine multi-bar rests
       in parts, as players' parts do.
     - *c.* **Short gaps aren't rests.** A gap under a sixteenth in a legato line is articulation, not a rest;
       write it as staccato or shorter duration instead.
406. **Written duration against played duration:** a staccato eighth against a legato quarter.
     - *a.* **Duration ratio as an articulation.** Measure played duration over written value; below 0.5 write
       staccato, 0.5-0.85 plain, above 0.85 tenuto or legato.
     - *b.* **Room-aware duration.** Measure note ends after removing the room's tail (with the decay model),
       so reverberation doesn't make every note look legato.
     - *c.* **Classical defaults.** Unslurred eighths in Mozart were played slightly detached by convention;
       don't mark staccato unless shorter than that default.
407. **The performance kept beside clean notation:** MusicXML's `attack` and `release` attributes
     (in divisions) on each note carry the played offsets. The score stays readable, and pajupilli
     can play the performance (474).
     - *a.* **Use `attack` and `release` with care.** Write offsets in divisions with a fine division count
       (e.g. 480 per quarter) so 5 ms timings survive.
     - *b.* **Check pajupilli reads them.** Confirm `musicxml.cc` applies `attack` and `release`; otherwise
       add it and test with a note shifted by 30 ms.
     - *c.* **Offsets as dynamics too.** Carry the played velocity in `<note dynamics>` beside the timing, so
       the performance includes level.
408. **Tempo changes as `<sound>`** with written words (rit., a tempo).
     - *a.* **Detect rit. by tempo slope.** Write "rit." when the tempo falls by more than 5 % over two bars,
       and "a tempo" when it returns.
     - *b.* **Match words to `<sound>`.** Put the words in `<direction-type><words>` and the tempo in `<sound
       tempo>` in the same `<direction>`.
     - *c.* **Expect none here.** The 22 s of K. 550 likely holds steady; a detected rit. means a tracking
       error.
409. **The rhythm language model** (296).
     - *a.* **An n-gram model of note values.** Train a trigram model over bar-position and note-value tokens
       from Classical 2/2 movements, and add its log-probability to the quantiser's cost.
     - *b.* **A small neural model instead.** Use a small recurrent or transformer model over score tokens,
       trained on Mozart and Haydn symphonies, to score candidate rhythms; compare its gain with the n-gram's.
     - *c.* **Falsify by shuffling.** Feed the model shuffled rhythms from K. 550; if it doesn't score them
       much lower than the real ones, it isn't helping.
410. **Beats as latent variables** in the note inference.
     - *a.* **Joint beat and note decoding.** Decode beats and notes in one dynamic Bayesian network (as in
       bar-pointer models by Whiteley, Cemgil and Godsill), so notes help place beats and beats place notes.
     - *b.* **Sample instead of decode.** Draw beat paths with a particle filter and keep the note posterior
       averaged over them, giving honest doubt where beats are uncertain.
     - *c.* **Fix the beats, test the gain.** Run with fixed tracker beats and with latent beats; keep the
       latent version only if the distance or rhythm errors improve.
411. **Metric position as a feature** for onset detection.
     - *a.* **Onset prior by bar position.** Multiply the onset detector's probability by a prior that depends
       on metric position (downbeat, half bar, eighth, sixteenth), learned from scores.
     - *b.* **Feature in a classifier.** Add the metric position (sine and cosine of the bar phase) as an
       input to the onset classifier, so it learns where onsets are likely.
     - *c.* **Don't over-trust it.** Syncopations exist; cap the prior so it can shift a weak onset by no more
       than a factor of two.
412. **The bar length from self-similarity.**
     - *a.* **Self-similarity matrix on chroma.** Compute a chroma self-similarity matrix and find the lag
       with the strongest off-diagonal stripes; it gives the bar or phrase length.
     - *b.* **Tempogram at bar level.** Use a Fourier tempogram of the onset envelope at low rates (0.5-2 Hz)
       to find the bar period.
     - *c.* **Phrase structure as a check.** Mozart's opening phrase is four bars; the self-similarity should
       show a four-bar period and its half.
413. **The tempo from the accompaniment's eighths:** very regular in this movement and very robust.
     - *a.* **Viola eighths as a metronome.** Track the viola stem's onsets alone and derive the tempo from
       their intervals; the eighths are very even in this movement.
     - *b.* **Weighted fusion.** Combine the eighth-derived tempo with the full-mix beat tracker, weighted by
       each one's local variance.
     - *c.* **Test robustness.** Check that the eighth-derived tempo stays steady through the forte, where
       other instruments mask the violas.
414. **Autocorrelation of the viola band's onset envelope.**
     - *a.* **Autocorrelation over 3 s windows.** Take the viola band's (300-1200 Hz) onset envelope and
       compute autocorrelation in 3 s windows; the first strong peak gives the eighth period.
     - *b.* **Comb filterbank instead.** Use a comb filterbank (Scheirer 1998) on the envelope and pick the
       resonating period; it handles slow tempo drift better.
     - *c.* **Cross-check with the melody.** The violins' melody should land on multiples of the same period;
       a mismatch points to a wrong band or octave error in the period.
415. **The score's time mapped to the performance's,** so that a clean score with its tempo map
     renders in time with the recording.
     - *a.* **Score-to-performance warp.** Store the mapping from score time to seconds as a piecewise-linear
       function through the beats, written as the tempo map.
     - *b.* **Dynamic time warping to the recording.** Align a render of the clean score to the recording with
       DTW on chroma and onset features, and read the warp as the tempo map.
     - *c.* **Test by render.** Render the clean score with the tempo map and measure onset deviation against
       the recording; target under 20 ms median.
416. **Judge the quantised score's render:** quantisation should cost almost nothing if the tempo map
     is right.
     - *a.* **Distance budget for quantisation.** Measure the Zimtohrli distance of the quantised render
       against the time-literal render; allow at most a small fraction (e.g. 2 %) increase.
     - *b.* **Localise the cost.** Compute the distance per bar and find the bars where quantisation costs
       most; those bars have tempo map errors or misread rhythms.
     - *c.* **Performance offsets added back.** Render the quantised score with the `attack`/`release` offsets
       (407) and check it equals the time-literal render's distance.
417. **Grace notes** (`<grace/>`) for short appoggiaturas.
     - *a.* **Short-note detector before a beat.** A note under 80 ms right before a beat, on a step above or
       below the main note, is a grace note; write `<grace/>` and take no time from the bar.
     - *b.* **Period practice.** Mozart's appoggiaturas were often played on the beat and long; write them as
       the main note's written appoggiatura only when short, otherwise as a full note.
     - *c.* **Check pajupilli's timing.** Confirm pajupilli plays `<grace/>` before or on the beat as wanted,
       and that the render matches the recording.
418. **Ornaments** (`<ornaments>`: trill, turn, mordent).
     - *a.* **Trill as fast alternation.** Detect fast (6-10 Hz) alternation between two adjacent pitches and
       write a trill on the main note.
     - *b.* **Turn and mordent templates.** Match short pitch patterns (three or four notes around a main
       note) to turn and mordent templates.
     - *c.* **Expect few here.** The opening of K. 550 has few ornaments; treat any detected trill as doubtful
       and test it by render.
419. **Fermatas** (`<fermata>`).
     - *a.* **Beat-track stall as the cue.** A fermata shows as a beat interval more than 1.5 times the local
       median with all parts held; write `<fermata>` on those notes and let the tempo map absorb the extra
       time.
     - *b.* **Fermata against rit.** A rit. stretches several beats gradually; a fermata stretches one; fit
       both shapes to the beat intervals and keep the better.
     - *c.* **A guard for this excerpt.** The 22 s of K. 550's opening hold no fermata, so a detected one
       flags a tracker failure; use it as a test that nothing fires here.
420. **Time and key signatures** from the meter and key analysis.
     - *a.* **Key by profile correlation.** Correlate the chroma histogram with Krumhansl-Kessler or Temperley
       key profiles; G minor should win, written as two flats with `<mode>minor</mode>`.
     - *b.* **Key from the bass and cadences.** Weight bass notes and chord ends more; a cadence onto G with
       an F♯ leading tone settles minor against B♭ major.
     - *c.* **Meter written as cut time.** Write `<time symbol="cut">` with 2/2, as Mozart wrote it, not 4/4.
421. **Repeat signs** where the structure repeats.
     - *a.* **Repeats from self-similarity.** Find long diagonal stripes in the self-similarity matrix over 8
       bars or more, and write repeat signs where a section repeats exactly.
     - *b.* **Write repeats only for literal repeats.** A varied repeat (different orchestration) is written
       out; test equality of the transcribed notes, not just the audio's similarity.
     - *c.* **Not in 22 s.** The exposition repeat of K. 550 lies far beyond the excerpt; this proposal
       matters only for full movements, so test it on a longer rendering first.
422. **Rhythms consistent between voices** in a part.
     - *a.* **Shared rhythm in one staff.** When two voices in a part move together, merge them into chords
       with one rhythm; differences under 30 ms are performance, not rhythm.
     - *b.* **Penalise rhythmic disagreement.** Add a cost in the quantiser when voices in one part differ in
       note value at the same onset, unless the evidence is strong.
     - *c.* **Divided violas as the test.** The divided violas play the same eighths; their two lines must
       quantise to identical rhythms.
423. **Rhythmic unisons** between parts (tutti chords) written aligned.
     - *a.* **Cluster onsets across parts.** Cluster onsets within 40 ms across all parts and snap each
       cluster to one score time, so tutti chords align on the page.
     - *b.* **Keep the spread in the performance.** Snap the written onset but keep each part's real offset in
       `attack` (407), so pajupilli still plays the spread.
     - *c.* **The forte's chords.** Test on the forte's tutti chords: every part's onset must land on the same
       division.
424. **The quantiser's confidence** kept, to show doubtful rhythms.
     - *a.* **Posterior margin per note.** Keep the quantiser's posterior for each note's value and onset, and
       store the log-probability margin to the second-best rhythm as the confidence.
     - *b.* **Entropy over the bar.** Compute the entropy of the rhythm lattice per bar with the
       forward-backward algorithm; a high-entropy bar is doubtful even when every single note looks certain.
     - *c.* **Calibrate it.** Check against the K. 550 score that notes given 90 % confidence are right about
       90 % of the time; if not, rescale with isotonic regression.
425. **Rhythm validated against the real score** (39).
     - *a.* **Align and count.** Align our score to Mozart's K. 550 bar by bar and count onset, value and
       pitch errors per part.
     - *b.* **Use a standard metric.** Report note-level F-measure with mir_eval's transcription metrics
       (onset 50 ms, with and without offsets) beside the rhythm error rate.
     - *c.* **Avoid tuning to the test.** Keep the real score for validation only; don't tune priors on it, or
       the measured accuracy loses meaning.

## N. Writing the MusicXML (426–450)

426. **Score order and groups:** flutes, oboes, clarinets, bassoons, horns, then violins I and II,
     violas, cellos and basses, with `<part-group>` brackets.
     - *a.* **Groups by family.** Write `<part-group type="start">` with bracket for woodwinds, brass and
       strings, and a brace or sub-bracket for violins I and II.
     - *b.* **Order from the instrument names.** Sort parts by a fixed table of instrument ranks (flute 1,
       oboe 2, clarinet 3, bassoon 4, horn 5, ...).
     - *c.* **Check in MuseScore.** Open the file in MuseScore and check the bracket layout and order.
427. **Instrument sounds** (`<instrument-sound>strings.violin`) for other players.
     - *a.* **Sound IDs from a table.** Map each part to its MusicXML standard sound ID (`wind.flutes.flute`,
       `brass.french-horn`, `strings.contrabass`) from one table in the writer.
     - *b.* **Natural horns named.** Use `brass.natural-horn` for the horns where the standard list has it, so
       a player knows they are valveless.
     - *c.* **Check what others play.** Import into MuseScore and another reader and confirm each part gets
       the right playback sound, not piano.
428. **Transposing instruments** written properly (106–108).
     - *a.* **Transpose at write time.** Keep sounding pitch inside, and write `<transpose>` with diatonic and
       chromatic steps for horns in B♭ alto (down a major second) and G (down a fourth).
     - *b.* **Horn parts without key signature.** Write natural horn parts without a key signature, as was the
       practice, with accidentals as needed.
     - *c.* **Round-trip test.** Read the written horn parts with pajupilli and check the rendered pitches
       equal the sounding pitches found by the fit.
429. **Clefs** (111).
     - *a.* **Clef by range per part.** Choose treble, alto or bass by the part's pitch median, with tenor
       clef for cello passages over A3.
     - *b.* **Avoid clef changes for one note.** Change clef only for passages of four notes or more; use
       ledger lines otherwise.
     - *c.* **Alto clef for the violas.** Always write the violas in alto clef; check pajupilli's reader
       handles `<clef><sign>C</sign><line>3</line>`.
430. **The key signature** (two flats).
     - *a.* **Key from the analysis.** Write `<key><fifths>-2</fifths><mode>minor</mode></key>` from the key
       analysis (420), not hard-coded.
     - *b.* **Accidentals relative to the key.** Spell F♯ and E♮ with accidentals against the two flats, and
       check enharmonic spelling (F♯ not G♭) by the key.
     - *c.* **Check by reading.** Count accidentals per bar; a high count suggests the key or spelling is
       wrong.
431. **Standard part names:** Flauto, Oboi, Fagotti, Corni in B♭ alto and in G, Violino I and II,
     Viola, Violoncello e Basso.
     - *a.* **Names as Mozart's score has them.** Use the Italian names in `<part-name>` and short forms (Fl.,
       Ob., Fg., Cor., Vl. I, Vla., Vc. e B.) in `<part-abbreviation>`, as printed editions do.
     - *b.* **Horn crook in the name.** Write "Corno I in B♭ alto" and "Corno II in G" so the crook shows on
       every system, as natural horn players need it.
     - *c.* **Names as a table, not code.** Keep Italian, English and German names in one table and choose by
       an option, so a modern player's part reads "Horn in B♭ alto" without code changes.
432. **Chords as `<chord/>`,** not as separate voices. Two voices a staff at most.
     - *a.* **Merge same-voice notes.** Write notes with the same onset and duration in one voice as
       `<chord/>`; limit to two voices per staff.
     - *b.* **Voice assignment by stem direction.** Use voice 1 (stems up) for the upper line and voice 2
       (down) for the lower when rhythms differ.
     - *c.* **Check playback.** Confirm pajupilli treats `<chord/>` notes as simultaneous, not as sequence.
433. **Notes starting and ending together** written as one chord.
     - *a.* **Tolerance for merging.** Merge notes in one voice that start within 20 ms and end within 40 ms
       into one chord; larger differences stay separate voices.
     - *b.* **Keep the differences in the performance.** Write the chord once but store each note's real start
       and end in `attack` and `release` (407), so pajupilli plays the slight spread.
     - *c.* **Musician's check.** A player reads a two-note chord with one stem easier than two voices; if a
       merge would hide a real melodic line (the violins' octaves), keep separate parts instead.
434. **"div." and "unis."** for divided strings.
     - *a.* **Mark where the line splits.** Write "div." as `<words>` above the staff where one part splits
       into two lines, and "unis." where it joins, at least one bar after the last split.
     - *b.* **Make pajupilli follow it.** Teach pajupilli's reader to give half the seats to each line after
       "div." and all of them after "unis.", so the render's level per line follows the text.
     - *c.* **Test on the violas.** The divided violas at the start of K. 550 must get "div." in bar 1 and no
       spurious "unis." in the opening bars.
435. **Dynamics under each staff,** and hairpins as `<wedge>`.
     - *a.* **Dynamics from fitted velocities.** Map fitted velocities to pp-ff with hysteresis, and write a
       mark only when the level changes by at least one step and stays for a bar.
     - *b.* **Hairpins from level slopes.** Write a `<wedge>` where the smoothed level rises or falls steadily
       by more than 3 dB over at least two beats; end it at the next written dynamic.
     - *c.* **Relative marks, as players read them.** Write dynamics relative to the context: the violins'
       melody is p in K. 550 even when it is the loudest line; take the forte as f for all, not a per-part dB
       value.
436. **Articulations:** staccato, accent, tenuto, slurs (as bowings), "pizz." and "arco".
     - *a.* **Each mark from its detector.** Staccato from the duration ratio (406), accents from attack
       strength over the context by 3 dB, slurs from 354, pizz./arco from 361.
     - *b.* **Fewer marks, more reliable.** Write a mark only when its detector's confidence passes 0.8; a
       clean page with sure marks helps a player more than a page full of guesses.
     - *c.* **Test by render difference.** Render with and without each mark type; keep a mark type in the
       writer only if pajupilli's render with it is closer to the recording.
437. **The tempo text** ("Molto allegro").
     - *a.* **Tempo word from the measured tempo.** Choose the word by the beat rate: a half-note beat near
       110-120 per minute is Molto allegro; write it with `<sound tempo>` set from the map.
     - *b.* **Words only when known.** If the work isn't identified, write the measured tempo as a metronome
       mark (`<metronome>`) and no Italian word.
     - *c.* **Let pajupilli read the word.** Check whether pajupilli's reader maps tempo words to a style
       (e.g. its director's phrasing); if so, the word affects the render and must be right.
438. **Metadata:** the work and composer only when the owner gives them; otherwise "transcription of
     a recording".
     - *a.* **Metadata from the owner only.** Fill `<work-title>` and `<creator type="composer">` only from a
       command-line option; default to "transcription of a recording".
     - *b.* **Identification as a suggestion.** Optionally match the transcription against a small set of
       public scores and print the best match on the console, never into the file.
     - *c.* **Source recording noted.** Write the source file name and its measured A in `<miscellaneous>`
       fields, so the provenance stays with the score.
439. **Credit:** "transcribed by nuotintaja".
     - *a.* **Encoder credit.** Write `<encoding><software>nuotintaja</software>` and the date, the standard
       place for the tool's credit.
     - *b.* **Visible credit.** Also write a `<credit>` text "transcribed by nuotintaja" at the page foot, so
       it survives a PDF export.
     - *c.* **Version in the credit.** Include the git commit of nuotintaja in `<encoding-description>`, so a
       score can be traced to the code that wrote it.
440. **No silent drops:** the writer drops notes over four voices. Remove them deliberately, or
     write them.
     - *a.* **Fail loudly.** Make the writer count dropped notes and stop with an error (or a printed list
       with times and pitches) unless an option allows drops.
     - *b.* **Overflow to a second staff.** When a part has more than four voices, write a divided part or a
       second staff ("Viola II") instead of dropping notes.
     - *c.* **Treat it as a reading error.** Five voices in one string part are unplayable by a section; flag
       the bar as doubtful (447) and send the notes back to the fit to be reassigned.
441. **Schema validation** and an import into MuseScore, to check the score reads well.
     - *a.* **XSD validation in the tests.** Validate every written file against the MusicXML 4.0 XSD with
       xmllint in `tools/test.py`, so a schema break fails the build.
     - *b.* **Headless MuseScore import.** Convert the file to PDF with MuseScore's command line (`mscore -o
       out.pdf`) and check it exits cleanly and the page count is plausible.
     - *c.* **A human read of one page.** Look at the first page as a player would: beams by beat, no
       collisions, readable rests; one look catches what a schema can't.
442. **A round trip:** our MusicXML, pajupilli, our reader, and the same MusicXML again.
     - *a.* **Note-set equality.** Write, render with pajupilli, transcribe the render, write again, and
       compare the two MusicXMLs note by note; differences show where the reader or writer loses information.
     - *b.* **Fixed point test.** Repeat the loop three times; a good system converges, a drifting one shows
       systematic bias (notes getting shorter each round, say).
     - *c.* **Distance as the measure.** Instead of exact equality, compare the Zimtohrli distance of the two
       renders; tiny differences in written form that don't change the sound are fine.
443. **One result file** that carries both clean notation and the performance (407).
     - *a.* **Two layers in one file.** Write clean notation as the notes and the performance in `attack`,
       `release` and `dynamics` attributes, so one file serves reader and player (pajupilli).
     - *b.* **A switch in pajupilli.** Give pajupilli an option to ignore the performance attributes, so the
       same file renders as written or as played.
     - *c.* **Test that both layers agree.** Render both ways and check the clean render stays within a small
       distance of the performance render; a large gap means the clean score is wrong.
444. **A MIDI of the performance** beside it, only if useful for other tools.
     - *a.* **MIDI from the performance layer.** Write a MIDI file from the performance timings and velocities
       for DAWs and other renderers, using the same tempo map.
     - *b.* **Only on request.** Make MIDI output an option off by default, since the owner wants one result
       file.
     - *c.* **Use for comparisons.** A MIDI lets other synthesizers or SoundFonts render the transcription, a
       quick check that our result isn't tuned to pajupilli's quirks.
445. **pajupilli reads everything written:** check `musicxml.cc` for each element used.
     - *a.* **A checklist from the writer.** List every MusicXML element and attribute the writer emits and
       grep `src/musicxml.cc` for each; missing ones get an issue or a reader change.
     - *b.* **Test file per element.** Write a tiny MusicXML per element (one fermata, one `<grace/>`, one
       `attack`) and render it; check the render differs from the file without the element.
     - *c.* **Warn on unknown elements.** Make pajupilli's reader print a warning for elements it skips, so
       nothing written is silently ignored.
446. **Confidence as colour:** uncertain notes coloured (the `color` attribute), for a human editor.
     - *a.* **Colour by posterior.** Map the note's confidence to a colour (`color="#FF0000"` red for under
       0.5, orange under 0.8).
     - *b.* **Colour by error type.** Use different colours for pitch doubt, rhythm doubt and part doubt, so
       an editor knows what to check.
     - *c.* **Check that colours survive.** Open in MuseScore and confirm the colours show; some readers
       ignore `color`, so add 447 as a fallback.
447. **Doubtful passages marked** with a text direction ("?").
     - *a.* **Text by bar.** Write a `<words>?</words>` direction above bars whose average confidence is below
       0.6.
     - *b.* **Specific text.** Write what is in doubt ("? rhythm", "? oboe or flute") rather than a bare
       question mark.
     - *c.* **Limit the marks.** At most one mark per bar per part, so the page stays readable.
448. **Rehearsal marks** at structural boundaries.
     - *a.* **Marks at phrase boundaries.** Place rehearsal marks (A, B, ...) at structural boundaries found
       by novelty in the self-similarity matrix.
     - *b.* **Marks at orchestration changes.** Place a mark where the instrumentation changes (winds enter,
       the forte tutti), as orchestral editions often do.
     - *c.* **Bar numbers instead.** For a 22 s excerpt, bar numbers at each system may serve better than
       letters; write `<measure number>` correctly and let rehearsal marks wait for longer pieces.
449. **The reference pitch written** (A = 459, or the original's after 101) and pajupilli's `-a4`.
     - *a.* **A fitted A with an error bar.** Estimate A as the weighted median cent offset of all sustained
       partials against equal temperament, and write it with its spread (e.g. 459 ± 1 Hz) in a
       `<miscellaneous-field>` as well as the text direction.
     - *b.* **Speed-up or real pitch.** 459/443 is about 1.036, roughly 61 cents; if 101 finds a sped-up copy,
       write the original's A and tempo, and keep 459 only as a note on the copy.
     - *c.* **Check the render's tuning.** Render with the written `-a4` and measure the cent offset of a few
       held notes (horns, wind chords) against the recording; it should be within 2-3 cents.
450. **No tempo scaling for the pitch:** the true tempo and pitch written directly.
     - *a.* **Two independent numbers.** Write the measured tempo map and the measured A separately, and pass
       `-a4` to pajupilli rather than transposing or time-stretching anything.
     - *b.* **Test the resampling hypothesis.** If both the pitch (+61 cents against 443) and the tempo are
       high by the same 3.6 %, a resampled copy is likely (100, 101); only then do pitch and tempo move
       together.
     - *c.* **Musician's check.** Compare the measured half-note tempo with common recorded tempos of this
       movement; a tempo far above them, together with high pitch, points to speed-up rather than a choice.

## O. pajupilli as a better forward model (451–475)

451. **Stable seeds per note** (43): the single most useful change for the inverse.
     - *a.* **Common random numbers per note.** Seed each note's noise by streamSeed over (part, onset tick,
       pitch, voice), so a note keeps its bow and breath noise when a neighbour changes. Paired renders then
       differ only by the change, as in the common-random-numbers method of simulation.
     - *b.* **Noise reported, not only removed.** Render K seed sets per candidate and report the mean
       Zimtohrli difference with its standard error. The fit accepts a change only when the difference is at
       least two standard errors.
     - *c.* **A one-note falsification.** Render twice with stable seeds and one viola eighth raised 1
       velocity step. A per-frame Zimtohrli trace should differ only inside that note and its room tail; any
       change elsewhere shows a stream still shared across notes.
452. **A low-chaos analysis mode** (44).
     - *a.* **Deterministic limit.** Set bow noise, breath turbulence, random vibrato phase and the director's
       timing jitter to zero while keeping each note's mean spectrum. Fit levels in this mode and turn chaos
       back on only for the final listening render.
     - *b.* **Chaos as a graded knob.** Make chaos a 0..1 scale and fit at 0.3, 0.6 and 1.0. Trust only the
       parameters (levels, lengths, room) that agree across the three; the rest are fitted to noise.
     - *c.* **The opposite: average takes.** Keep full chaos and average 8 takes per evaluation. Compare the
       cost per unit of noise reduction with the low-chaos mode before building it.
453. **`-a4`** for the reference pitch.
     - *a.* **A4 measured from the recording.** Histogram the frequencies of stable partials over the 22 s
       modulo 100 cents and take the peak. A4 = 459 Hz is about +73 cents from 440, so a wrong guess moves
       every partial by a third of a semitone.
     - *b.* **A4 as a slow curve.** Let the reference drift a few cents over the excerpt, as orchestras rise
       in the forte. Pass it as a tuning line with one knot every 2 to 4 bars.
     - *c.* **Test for a speed-changed transfer.** 459 Hz is high for any orchestra; a transfer running about
       4.3 % fast would explain it. If so, tempo and room decay are scaled too, and resampling the recording
       to A4 = 440 fixes all three at once.
454. **A measured room:** RT per octave, EDT, DRR.
     - *a.* **Room fitted, not chosen.** Estimate RT per octave from free decays after phrase ends with a
       maximum-likelihood estimator (Ratnam et al., Löllmann et al.). Set pajupilli's room absorption per
       octave to match instead of picking "church".
     - *b.* **EDT and C80 as the targets.** The -25 dB/s while notes are held is early decay. Fit EDT and
       clarity C80 per octave first, since the judge hears those more than the late tail.
     - *c.* **A concert-hall prior.** Recordings of Mozart 40 are mostly made in halls with RT near 2 s at 500
       Hz. Start from that prior and test RT 4 s against the decay in the rest before the violins' melody
       returns.
455. **A microphone distance knob** for the DRR.
     - *a.* **Distance per section.** Give each section its own distance: strings near the main pair, winds
       and horns 3 to 5 m farther. DRR then differs by section, as on a real stage.
     - *b.* **Blind DRR per band.** Estimate DRR from the ratio of energy in the first 50 ms after each onset
       to the energy after it, per octave band. Set the knob per band from the median over onsets.
     - *c.* **Distance also tilts the spectrum.** A far microphone loses highs from air absorption and
       directivity, a few dB above 4 kHz. Couple the knob to a high-shelf tilt and test it on the violins'
       upper partials.
456. **Section sizes per part** from the MusicXML (`<players>` or a text such as "10 Vn.").
     - *a.* **Section size from the audio.** A section widens each partial and adds slow beating from detuned
       players. Measure partial width and amplitude-modulation rate on the violins' held notes and map them to
       a player count with pajupilli renders of 1, 4, 8 and 12 players.
     - *b.* **A period prior.** Mozart's Vienna strings could be as small as 6-6-4-3-3, modern orchestras
       14-12-10-8-6. Choose between them by the wind-to-string level ratio in the tutti.
     - *c.* **Written back to the score.** Write the fitted sizes into the output MusicXML as `<players>` so a
       re-render uses them. Check that MuseScore keeps the element on import and export.
457. **Seating and pan per part.**
     - *a.* **Pan from the stereo cues.** Measure inter-channel level and phase difference per band where one
       part is exposed, such as the violins' melody over the violas. Place each part at the measured angle.
     - *b.* **Two seatings as hypotheses.** Compare the modern layout (violins I and II left, cellos right)
       with the antiphonal one (violins I left, II right), common in period ensembles. Keep the one the stereo
       fits better.
     - *c.* **A cheap test of worth.** Render with all parts in the centre and with the best seating. If
       Zimtohrli moves less than 0.0001, drop seating from the fit for now.
458. **Volume lines off** when the file carries its own dynamics (they cost 0.0008 here).
     - *a.* **Narrower, not off.** Keep the volume lines but limit them to ±1.5 dB when the file has dynamics.
       Measure whether the 0.0008 cost falls while the phrasing stays.
     - *b.* **One line, from the file.** Let the director read the file's hairpins and marks as the line
       itself, so the file and the director agree instead of adding.
     - *c.* **The line as a fitted curve.** Fit each part's slow level as a spline with one knot per bar, and
       fit only the note-to-note residual per note. The volume line then carries what the recording does, not
       what the director guesses.
459. **A stem server:** a persistent pajupilli process rendering single notes in batches, much faster
     than a process per stem.
     - *a.* **A note cache on disk.** Key single rendered notes by (program, pitch, velocity, length, seed)
       and keep them. Most fit steps change a few notes, so most notes come from the cache.
     - *b.* **Render only the change.** Render the changed note old and new, and add the difference to the
       stem. The non-additivity measured in 461 tells when this is safe.
     - *c.* **Fork a warm process.** Load tables once and fork per batch. This gives much of the speed of a
       server without a protocol to design.
460. **Dry render plus a separate room pass,** so that a room change costs no instrument renders.
     - *a.* **A parametric room fitted on dry stems.** Render dry stems once and fit per-band RT and DRR of a
       parametric reverb (an FDN or Polack's noise-times-exponential tail) by gradient. Each room step then
       costs a convolution.
     - *b.* **A room pass per stem.** Each section stands at its own place, so give each stem its own source
       position in the room pass. It stays cheap and keeps the stage.
     - *c.* **Check equivalence first.** Body lobes and directivity may couple to the room inside pajupilli.
       Compare an in-render room with a post-pass room on one stem; adopt the split if the difference is below
       the take noise.
461. **Per-part stems from a full render,** so that the non-additivity can be measured and fitted.
     - *a.* **Leave-one-out renders.** Render the full score and the score without one part. Full minus
       leave-out is the part's effective contribution; its distance from the solo stem is the non-additivity.
     - *b.* **Non-additivity as a gain per band.** Model the difference as one gain per part and octave band,
       fitted once from a full render. The fit then corrects stems by that gain.
     - *c.* **The players' balance.** In tutti players listen and adjust, and pajupilli's director does the
       same. Render with balancing off to see how much of the non-additivity is balance and how much is the
       room.
462. **Per-note contributions in context,** if the architecture allows.
     - *a.* **An energy track per note.** Let pajupilli write each note's energy per band and 10 ms beside the
       audio. The fit then has the note's footprint in context without extra renders.
     - *b.* **All gradients in two renders.** Perturb every note by ±0.5 dB with random signs under common
       seeds (SPSA, Spall). Two renders give a noisy gradient for all notes at once.
     - *c.* **Only the notes that matter.** Compute context contributions for the violins' long melody notes
       and the basses, and treat the violas' many small eighths additively.
463. **A wider ff for sections,** if 325 shows the range is narrow.
     - *a.* **Measure a real section's range.** String sections span about 30 to 40 dB from pp to ff. Compare
       that with pajupilli's velocity 1 to 127 map for each section.
     - *b.* **Brightness, not only level.** Loudness is judged by timbre too. At ff add bow force and upper
       partials rather than more gain, so the forte sounds forte at the same level.
     - *c.* **A cheap test.** Fit the forte bars with velocity unbounded. If fitted values pile up at 127, the
       range is narrow; if not, leave it.
464. **The horn's level curve fixed** (335).
     - *a.* **Equal loudness per key.** Refit the horn's level row so every note is A-weighted equal in a
       room, the way the recorders were fixed.
     - *b.* **Fit on the notes used.** The horns in Mozart 40 (one in B-flat alto, one in G) hold a few
       pitches. Fit the curve on those pitches and velocities first.
     - *c.* **Balanced against the bassoons.** Render a passage where horns and bassoons hold the same chord
       and compare their levels with a recording; the horn should not stand out at the same dynamic.
465. **A natural-horn mode** (crooks, stopped notes) for Classical scores.
     - *a.* **Stopped notes by filter.** Hand stopping lowers level by roughly 6 to 10 dB and darkens the
       sound. Model it as a bell filter, applied automatically to notes outside the crook's harmonic series.
     - *b.* **Crook from the transposition.** Read the crook from the MusicXML transposition (B-flat alto, G).
       Open notes then follow the harmonic series of that crook.
     - *c.* **Check one note.** If the recording uses natural horns, stopped notes show weaker upper partials.
       Compare one such note against an open note of similar pitch.
466. **A historically informed mode** (gut strings, little vibrato, lighter bows) chosen by era or by
     the evidence of 227.
     - *a.* **Vibrato as evidence.** Measure vibrato depth on the violins' long notes. Depth under about 10
       cents on most notes points to period practice; choose the mode from that.
     - *b.* **Gut strings as a material.** Gut has more damping of high partials and a different
       inharmonicity. Add it as a string material knob and fit its share on the cellos' and basses' long
       notes.
     - *c.* **Tempo as evidence.** Period ensembles take the Molto allegro faster. Use the measured tempo as
       one more vote for the mode.
467. **Classical bow strokes** for detached eighths (the bell articulation).
     - *a.* **Articulation fitted per part.** Measure the violas' eighths' sounding length over IOI and their
       decay shape. Set the bell strength per part from those numbers.
     - *b.* **What violists play.** The violas' quiet repeated eighths are usually played on the string, light
       detaché in the upper half, not spiccato. Render both and let the judge decide.
     - *c.* **Template matching.** Build envelope templates for detaché, martelé and spiccato from pajupilli.
       Pick per note the template nearest to the recording's envelope.
468. **Onset latency per instrument documented** and offered as a table (142).
     - *a.* **Measured, not estimated.** Render each instrument at several pitches and velocities and find the
       perceptual onset, for example 10 dB under the first peak. Tabulate it against written time.
     - *b.* **Used in reverse.** Shift written onsets in the output by the table, so rendered onsets match the
       recording while the score stays clean.
     - *c.* **Net of planned anticipation.** Players already play ahead on slow-speaking instruments, as
       pajupilli's double bass does. Document the raw latency and the planned anticipation separately.
469. **An explicit `-seed N`** for takes, instead of the ±1 velocity jitter.
     - *a.* **A take stream.** Add an entry in src/streams.h and seed every stream of take N from
       streamSeed(Stream::kTake, N). Takes then differ only by their seed.
     - *b.* **Antithetic takes.** Pair takes so that their jitters are opposite, such as +1 and -1 velocity.
       Antithetic variates lower the variance of the mean for the same number of renders.
     - *c.* **A zero-spread test.** With a fixed seed and no jitter, two renders must give identical audio.
       Any difference shows randomness outside the seeds, such as thread timing.
470. **Faster renders** (parts in parallel), for more takes.
     - *a.* **Parallel and bitwise equal.** Render parts in parallel but mix in a fixed order, so the output
       is bit-identical to the serial render.
     - *b.* **A cheaper analysis render.** Fit with a lower internal oversampling and render the final at full
       quality. Check that the rank order of candidates agrees between the two.
     - *c.* **Render only a window.** Render 2 s around a changed note plus its room tail and splice it into
       the stored mix.
471. **The director's dynamics readable** from a log, so they can be aligned with what was asked.
     - *a.* **A gain CSV.** Write each part's director gain every 10 ms to a CSV. Plot it against the fitted
       level curve to see where they fight.
     - *b.* **Replay the log.** Feed the logged gains back with the director off. The render should be
       unchanged; if not, the director has hidden state.
     - *c.* **Against a conductor's reading.** The opening stays piano until the first forte. The log should
       show the parts held down until then and the forte reached together.
472. **`attack` and `release` offsets read from MusicXML** (407).
     - *a.* **The fit writes them.** Let the transcription carry fitted onset and release offsets in the
       MusicXML. A re-render reproduces the timing without changing the notated durations.
     - *b.* **Soft, not hard.** Treat the offsets as priors with a penalty, so they stay small and the score
       stays readable.
     - *c.* **A round-trip test.** Export, reimport and render. Onsets should match the original within 1 ms.
473. **A measured or estimated impulse response** as a room (convolution).
     - *a.* **A blind IR.** Build an IR from the recording's decays per band as noise times an exponential
       (Polack's model). Convolve dry stems with it.
     - *b.* **A measured hall.** Take an open measured hall IR, for example from OpenAIR, whose RT and EDT are
       closest to the recording's.
     - *c.* **Hybrid.** Keep pajupilli's early reflections from the geometry and convolve only the late tail
       with the estimated IR.
474. **Performance timing from attack and release** with the director off, the clean notation shown.
     - *a.* **Two layers.** Keep a quantised score layer and a performance layer of offsets. The render reads
       the performance layer, the reader sees the score.
     - *b.* **Sections move together.** Fit offsets per note with a prior that players of one section share
       timing. This removes noise from single-note fits.
     - *c.* **Director on against fitted timing.** Render the clean notation with the director on and with
       fitted offsets and the director off. Keep whichever the judge prefers.
475. **A "listen" mode** that renders the recording's room and chain, so the owner hears the
     transcription as the recording would sound.
     - *a.* **Loudness-matched A/B.** Render with the estimated room, microphone distance and EQ tilt, matched
       to the recording in LUFS. The owner then hears only differences in the notes.
     - *b.* **The opposite direction.** Dereverberate the recording (for example with WPE, Nakatani et al.)
       and compare it with a dry render, so the owner hears the notes without the room.
     - *c.* **Short checkpoints.** Offer 10 to 40 s pairs with the change starting at 2 s, as mpv command
       lines.

## P. Data, benchmarks and learning (476–490)

476. **A synthetic corpus:** pajupilli renders of public-domain Classical MusicXML with exact truth,
     for training and testing every module.
     - *a.* **Domain randomisation.** Vary room, seed, A4, section sizes and microphone distance per render,
       so no module learns one setting.
     - *b.* **Mozart first.** Start with Classical scores close to K. 550, for example other Mozart and Haydn
       symphonies from public-domain editions. The texture then matches the target.
     - *c.* **Measure the gap.** Tune a module on the synthetic corpus and test it on real recordings. The
       difference is the simulation-to-real gap, and it says how far synthetic truth can be trusted.
477. **MusicNet** (real recordings with aligned labels) for validation.
     - *a.* **Ensemble pieces only.** MusicNet has 330 chamber recordings. Use those with strings and winds
       and skip solo piano.
     - *b.* **Check the labels.** MusicNet's labels are aligned by DTW and have known timing errors. Measure
       them on a few pieces before trusting onset scores.
     - *c.* **Quartets for 490.** Use MusicNet's string quartets as the real-recording half of the string
       quartet test.
478. **URMP** (separate tracks of chamber ensembles) for instrument identification and separation.
     - *a.* **Mixed into rooms.** Mix URMP's separate tracks and add our measured rooms. Score separation and
       instrument identification against the dry tracks.
     - *b.* **Calibrate pajupilli.** Use URMP's single violin, viola, cello, flute, oboe, bassoon and horn
       tracks to check pajupilli's level and timbre per pitch.
     - *c.* **Timbre embeddings.** Learn an instrument embedding per stem on URMP and use it as a prior when
       assigning notes to instruments.
479. **PHENICX-Anechoic** for orchestral separation, with our measured rooms added.
     - *a.* **The Mozart excerpt.** PHENICX-Anechoic includes a Mozart excerpt; tune thresholds there first,
       since its instrumentation is closest to K. 550.
     - *b.* **Accuracy against RT.** Convolve the anechoic tracks with rooms of RT 1 to 5 s and plot
       transcription accuracy against RT. The slope shows how much room the method can bear.
     - *c.* **Real non-additivity.** Compare each section's track with the mix to measure non-additivity in
       real playing, and compare it with pajupilli's from 461.
480. **The Aalto anechoic orchestral recordings** put through known rooms, to test room estimation
     and dereverberation against truth.
     - *a.* **Bias at long RT.** Pass the anechoic recordings through IRs of RT 1 to 5 s and check the RT
       estimator's bias at 4 s, where the church sits.
     - *b.* **Directivity check.** The Aalto recordings captured several microphones per instrument. Compare
       their directivity with pajupilli's body lobes.
     - *c.* **Dereverberation against truth.** Apply WPE or spectral subtraction (Lebart et al.) and compare
       the result with the anechoic truth.
481. **Bach10** as a multipitch baseline.
     - *a.* **Tune the multipitch thresholds.** Use Bach10's frame-level F0 truth to set our salience
       thresholds and report multipitch accuracy.
     - *b.* **Add room.** Convolve Bach10 with rooms of increasing RT and measure how fast accuracy falls.
     - *c.* **Against the dataset's baseline.** Compare with the multipitch tracker published with Bach10 by
       Duan et al., so our numbers have a known reference.
482. **Benchmark against MT3 and YourMT3+** on the MusicNet test set.
     - *a.* **On our own metric.** Transcribe Mozart 40 with MT3 and YourMT3+, render their output with
       pajupilli and judge it with Zimtohrli like our own transcription.
     - *b.* **As a starting point.** Use their notes as the initial guess for our fit and see whether the fit
       improves them.
     - *c.* **Standard scores.** Report note F1 with and without offsets using mir_eval, so results compare
       with the literature.
483. **A distribution of recording chains** (EQ, compression, codecs) learned from real recordings,
     for augmentation.
     - *a.* **A simple parametric chain.** Sample a tilt EQ, a low shelf, gentle multiband compression and MP3
       at 128 to 320 kbit/s. This covers most real chains.
     - *b.* **This recording's chain.** Compare the recording's long-term spectrum with a render's. The ratio
       estimates the chain's EQ for this file.
     - *c.* **Test whether it matters.** Code a render as MP3 at 192 kbit/s and measure the Zimtohrli change.
       If it is below 0.0001, codecs can be left out.
484. **Measured halls' impulse responses** (for example OpenAIR) for realistic rooms.
     - *a.* **Matched by measures.** Choose IRs whose EDT, RT per octave and C80 are closest to the
       recording's.
     - *b.* **Several source positions.** Use IR sets with several sources on stage, so each section gets its
       own IR.
     - *c.* **Parametric against measured.** Compare a measured IR with a fitted parametric room on the same
       file. If the parametric one fits as well, keep it, since its parameters can be fitted.
485. **The RT estimator trained on them** (307).
     - *a.* **A small network.** Train a small CNN on reverberant music made from anechoic sources and
       measured IRs, as in the ACE Challenge for speech.
     - *b.* **Correct a classical estimator.** Keep the ML estimator and learn only a bias correction for
       music, whose held notes hide free decays.
     - *c.* **Test on known rooms.** Test on Aalto recordings convolved with known IRs not used in training.
486. **Thresholds tuned across many pieces,** not on Mozart 40 alone.
     - *a.* **Leave one piece out.** Tune on all pieces but one and test on the one left out, in turn.
     - *b.* **Hierarchical thresholds.** Fit a global threshold with a per-piece offset under a shared prior.
       Pieces with little data then fall back on the global value.
     - *c.* **Tune for the worst piece.** Choose thresholds that minimise the worst piece's error, not the
       mean, so no texture fails badly.
487. **Active learning:** the owner marks wrong notes in a score editor, and the system learns from
     them.
     - *a.* **Ask about the uncertain notes.** Show the owner only the notes with the largest posterior
       uncertainty or the smallest Zimtohrli margin.
     - *b.* **Corrections as constraints.** Fix a corrected note and refit its neighbours, since a wrong note
       often shifts levels around it.
     - *c.* **Mark by ear.** Let the owner tap wrong moments while listening to an A/B, and turn the times
       into candidate notes.
488. **The owner's hints as inputs:** the instrumentation, the key, the tempo, the version.
     "Flute, 2 oboes, 2 bassoons, 2 horns, strings" is a strong prior for K. 550.
     - *a.* **Ask the version.** K. 550 exists without and with clarinets; the hint given is the first
       version. A version hint removes a whole instrument from the search.
     - *b.* **Tempo as a hint.** A given tempo (Molto allegro, about half note = 100 to 120) narrows beat
       tracking to one octave of tempo.
     - *c.* **The score as a hint.** With the public-domain score, align it to the recording by DTW and fit
       only levels, timing and room. This turns transcription into score-informed alignment.
489. **Recording metadata** (orchestra size, period instruments) as priors.
     - *a.* **Priors from tags.** Read the orchestra and label from the file's tags or notes, and map them to
       size, period instruments and A4.
     - *b.* **The source medium.** If the source is an LP or tape transfer, speed errors are likely, which
       fits A4 = 459. Raise the prior for a resampled recording.
     - *c.* **Test each prior.** Add one prior at a time and keep it only if the judge improves.
490. **A string quartet test:** the `/home/jyrki/midi/strings` scores rendered by pajupilli, and a
     real recording of one of them.
     - *a.* **Own render first.** Transcribe pajupilli's own render of a quartet, where truth is exact, before
       the real recording.
     - *b.* **Approved references.** Use the approved renders in /home/jyrki/midi/strings as the synthetic
       half, since the owner has heard them.
     - *c.* **Room or notes.** Render the true score through the estimated room of the real recording. The
       judge's distance then shows how much error is room and how much is notes.

## Q. The way of working (491–500)

(2026-12-14, the owner: the aim is one inverse of one forward model; outside tools such as YourMT3 are baselines and
diagnostics, not stages of the method. README, "The aim: one inverse of one forward model".)

491. **Fix the judge's noise first** (43, 451). Changes of 0.00002 then become measurable instead of
     0.0001.
     - *a.* **Measure the noise.** Repeat one configuration 20 times and report the standard deviation of
       Zimtohrli. The target is below 0.00002.
     - *b.* **Paired differences.** Compare candidates by paired renders with shared seeds instead of absolute
       values, which cancels most of the noise.
     - *c.* **Live with the noise.** Keep the noise and decide each change by a sign test over takes,
       accepting only changes that win most pairs.
492. **The room second** (section A, the owner's point), then the levels again.
     - *a.* **Alternate.** Fit the room with notes fixed, then levels with the room fixed, and repeat a few
       rounds.
     - *b.* **Jointly with the global level.** Room and overall level trade off directly, so fit them
       together, then the per-note levels.
     - *c.* **Ear first.** Give the owner an A/B of two rooms before refitting levels, since the owner raised
       the room.
493. **Then notes as events** (116, 168).
     - *a.* **Onsets by spectral flux.** Detect events by spectral flux per band, tuned for soft string
       attacks.
     - *b.* **A note state model.** Model each note as attack, sustain and decay (Benetos and Dixon 2013), so
       events have a shape and not just a start.
     - *c.* **Count the violas' eighths.** Test on the violas' repeated eighths: the event count should equal
       the written count.
494. **Then instruments under constraints** (210–213).
     - *a.* **Range and polyphony.** Use each instrument's range and polyphony: violas not under C3, one line
       per wind.
     - *b.* **Doublings.** Prefer known Classical doublings, such as bassoons with the basses, when the
       spectrum allows both.
     - *c.* **A score probability.** Add a music language model's probability of the parts as a cost term
       (Sigtia et al.).
495. **Then the written score** (402).
     - *a.* **Performance to score.** Quantise with a tempo map and convert performance to score, for example
       with Beyer and Dai's transformer.
     - *b.* **Classical conventions.** Write the violas' eighths divisi, beam by beat, and mark piano once at
       the start.
     - *c.* **Check by eye.** Open the result in MuseScore and compare it with the printed score bar by bar.
496. **A table of every experiment** (the `bx*.log` files) with pooled results.
     - *a.* **One row per run.** Write a JSONL row per run with git hash, knobs, Zimtohrli mean, standard
       deviation and take count.
     - *b.* **Pooled by model.** Pool runs with a mixed-effects model that separates the change's effect from
       take noise.
     - *c.* **Negative results too.** Record failed ideas with their numbers, so they are not tried again.
497. **Unit tests on synthetic truth** for every module.
     - *a.* **Tiny truths.** Give each module a test with one note, two notes and a known room.
     - *b.* **Property tests.** Test invariances, such as a 6 dB gain on input giving the same notes.
     - *c.* **Tolerances from noise.** Set regression tolerances from the measured take noise, not by guess.
498. **A second piece of another texture,** against overfitting Mozart 40.
     - *a.* **A slow movement.** Take a slow movement, such as the Andante of K. 550, where room and legato
       dominate.
     - *b.* **Chamber music.** Use a string quartet, which tests separation within one family (490).
     - *c.* **A loud unison.** Use a tutti unison opening, such as Beethoven 5, which tests sections and room
       in forte.
499. **Listening checkpoints for the owner** (A/B, the change at 2 s).
     - *a.* **Hidden reference.** Use a MUSHRA-like test (ITU-R BS.1534) with the recording as hidden
       reference.
     - *b.* **Short loops for detail.** Give 1 to 2 s loops for a single note question and 10 to 40 s for
       overall sound.
     - *c.* **Ask what changed.** Name the instrument, the change and the seconds with each pair, so the owner
       knows where to listen.
500. **Each component's measured effect in the README,** like a paper's ablation table.
     - *a.* **Leave one component out.** Remove each component in turn and report the change with a confidence
       interval.
     - *b.* **In the order built.** Add components cumulatively in the order of section Q, so each row shows
       its gain.
     - *c.* **Cost beside effect.** Report render time per component beside its effect, so cheap wins stand
       out.

## References

- Ratnam et al. (2003), blind estimation of reverberation time by maximum likelihood:
  https://www.ee.columbia.edu/~dpwe/papers/Ratnam03-reverb.pdf
- Löllmann, Brendel, Kellermann (2018), efficient ML estimator for blind reverberation time
  estimation: https://cris.fau.de/publications/200964036
- Kendrick et al., blind RT from music and speech (fastest decaying segments):
  https://salford-repository.worktribe.com/OutputFile/1498685
- Adrian, Bitzer (EUSIPCO 2014), reverberation estimation for music:
  https://new.eurasip.org/Proceedings/Eusipco/Eusipco2014/HTML/papers/1569924725.pdf
- Lebart, Boucher, Denbigh (2001), late reverberation suppression by spectral subtraction:
  https://www.ee.columbia.edu/~dpwe/papers/LebBD01-ssdereverv.pdf
- Mohammadiha, Doclo (2016), dereverberation with a nonnegative convolutive transfer function and
  NMF: https://arxiv.org/pdf/1709.05557
- Benetos, Dixon (2012), multiple-instrument transcription with shift-invariant PLCA:
  https://openaccess.city.ac.uk/id/eprint/2427/1/benetosdixon_cmj.pdf
- Benetos, Dixon (2013), temporally constrained shift-invariant model (attack, sustain, decay):
  https://openaccess.city.ac.uk/2155
- Sigtia, Benetos et al. (ISMIR 2014), an RNN music language model as a prior for transcription:
  https://archives.ismir.net/ismir2014/paper/000142.pdf
- Sigtia, Benetos, Dixon (2015/16), end-to-end polyphonic transcription:
  https://arxiv.org/pdf/1508.01774
- Chang, Benetos, Kirchhoff, Dixon (MLSP 2024), YourMT3+: https://arxiv.org/abs/2407.04822
- Zeng, He, Wang (IJCAI 2024), end-to-end polyphonic audio-to-score with hierarchical decoding:
  https://ijcai.org/proceedings/2024/862
- Beyer, Dai (ISMIR 2024), performance MIDI to MusicXML score with transformers:
  https://arxiv.org/abs/2410.00210
- Torres, Peeters, Richard (2025), the Inverse Drum Machine: https://arxiv.org/abs/2505.03337
- Kawamura et al., a DDSP mixture model for analysis-by-synthesis: https://arxiv.org/abs/2202.00200
- Hayes et al. (2024), a review of differentiable DSP:
  https://frontiersin.org/articles/10.3389/frsip.2023.1284100/full
- Tunturi et al. (2025), score-informed separation of classical music:
  https://arxiv.org/abs/2503.07352
- Miron, timbre- and score-informed orchestral separation, PHENICX-Anechoic:
  https://zenodo.org/record/1163675
</content>
</invoke>
