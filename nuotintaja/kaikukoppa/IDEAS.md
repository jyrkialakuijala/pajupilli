# kaikukoppa: 300 ideas for taking the body off better (2026-12-12)

**The state.** The truth comes from pajupilli's `PJ_BODY_OUT`. On the judged pieces (zr, 1 untouched, 0
perfect):
- **Single-bridge instruments** (bowed strings, guitars, banjo, koto): the fixed inverse (`auto`) gives
  0.60, the learned gain alone 0.59, and the cascade (fixed inverse, then learned gain) 0.47.
- **The boards** (piano, harpsichord, dulcimer, harp): the learned gain gives 0.66–0.85. The ideal gain
  per twelfth of an octave and 10 ms reaches 0.07–0.34, so the resolution is enough and the estimate is
  what's missing.
- **What failed:**
  - `keyeq`: two pieces disagree by up to 5 dB on one key's partial.
  - The steel guitar: its pick click, which doesn't pass through the body, broke the Wiener filter.
  - Each instrument has only one scale and one line to learn from.

**The ten to try first:** 13, 37, 52, 61, 88, 104, 126, 151, 183, 236.

## A. The truth and the test set (1–25)

1. Render each instrument's learning set ten times larger: four scales (chromatic, by thirds, arpeggios, repeated notes) and six drawn lines, for keyeq's and learned's statistics.
2. Add drawn lines at three tempi (0.1, 0.3, 1 s notes), so the learned gain sees the body's ring both cut short and left free.
3. Render every learning piece at pp, mf and ff, separately, so level-dependent features are not confounded with the piece.
4. Render the same lines with `PJ_NOTE_SEEDS` 1, 2 and 3: the same notes played by another performance, to measure how much the 5 dB key disagreement is the performance and how much the board.
5. Keep a third, never-tuned piece class (real music: Bach suites for strings, a Chopin prelude for the piano, a Sor study for the guitar) purely for the final report.
6. Write each render's notes with their string or course (bowed string, guitar string and fret) as a side file, as pajupilli plays them, so string-aware methods can be judged.
7. Dump the bowed body's bridge force and the radiated pressure at once (both from one render), to check that `PJ_BODY_OUT`'s ×0.15 and the dipole/beam switches leave only the body between them.
8. Check that `PJ_BODY_OUT` leaves the piano's action knocks in both renders equally (they are kept now), and decide whether the truth should include them.
9. Add a `PJ_BODY_OUT=2` that keeps the body's lowest air mode (A0, Helmholtz) and takes the rest, to test whether the boom or the plate modes matter more for zr.
10. Add `PJ_BODY_OUT` levels in between (the body's Q scaled 0.5×, 0.25×) as softer truths, to learn a "body amount" knob rather than all or nothing.
11. Render sustained single notes on every key (1 s, mf) for every instrument as a key-by-key reference table, separately from the music.
12. Render the guitar both with and without its pick click (a knob for the click) so the click's effect on every method can be judged apart.
13. **Render the steel guitar's truth with the pick click removed from both renders, and add a matching click detector to the method, so the Wiener filter's failure is fixed at its cause.**
14. Render all 12 instruments in a second pajupilli body variant where one exists (two violins, two guitars) to test generalisation across bodies.
15. Add sitar, shamisen, kalimba, archtop guitar and erhu to the test set, as `INSTRUMENTS.md` lists.
16. Pad renders with 1 s of tail so the body's ring after the last note is judged.
17. Store the strings-over-body transfer per key (the ideal 1/12-octave gain) as a target table, to be read by key-aware methods.
18. Make a test piece where two notes alternate on two adjacent keys, to measure how fast the board's response changes from key to key.
19. Make a test piece of chords only, so the boards' interaction between simultaneous keys is measured.
20. Make a test piece of repeated notes on one key, at several dynamics, to measure the board's run-to-run consistency without key changes.
21. Render pieces with the sustain pedal down and up, since the piano's sympathetic strings feed the board differently.
22. Version the corpus (a hash of pajupilli's build and knobs in each wav's name) so results stay comparable as the instruments change.
23. Write a corpus check that warns if body and strings renders differ in length, or if the strings render is silent where the body is not.
24. Record per-file loudness of both renders, to catch the scale factors (0.15, 0.4, 0.55, 0.3, 1.0) drifting with code changes.
25. Make a 3 s micro-corpus (one note pair per instrument) for 1-minute iterations of new methods, per the owner's short-file rule.

## B. Fixed inverses (26–50)

26. Fit `eq` on the median, not the sum, of frame spectra, so a few loud notes don't dominate the body's estimate.
27. Fit `eq` per dynamic level (pp, mf, ff) and pick by the input's level, for bodies with a nonlinear top (the cello's `BODYNL`).
28. Smooth `eq`'s gain in 1/24 octave instead of 1/12 and judge; the ideal-gain test showed 1/24 slightly better.
29. Limit `eq`'s boosts to +12 dB and cuts to −24 dB, since deep boosts amplify noise and the click.
30. Fit `eq` on the strings-only pieces' steady parts (attacks masked out), so the gain is not biased by attack noise.
31. Build a minimum-phase version of `eq` (from the cepstrum of the gain) and compare it with the zero-phase one, since the body is a causal system.
32. Fit the Wiener filter with more taps ahead (4, 8) and fewer behind, to check whether non-causality is what's helping.
33. Regularise the Wiener filter towards `eq` (ridge towards the EQ's gain at tap 0, not towards 0), so it never does worse than the EQ.
34. Fit the Wiener filter per STFT bin group (1/12 octave) instead of per bin, with taps shared within the group, to reduce variance.
35. Use the Wiener filter only below 1 kHz (where the body's modes are sparse) and `eq` above.
36. Use the Wiener filter only on the low string instruments (cello, bass) where it won, chosen per instrument by `auto`.
37. **Have `auto` choose per frequency band, not per instrument: for each 1/3-octave band pick eq or wiener by its learning-piece error, and combine them.**
38. Add a third `auto` candidate: Wiener filter with ridge 0.1 at 4096/1024, which was best on colour.
39. Fit the Wiener filter in two passes: first the body's average gain, then the residual ringing filter.
40. Replace the STFT Wiener filter by a time-domain inverse FIR (least squares, 4096 taps) on the learning pairs.
41. Fit an IIR inverse (a body model of 30 resonances inverted: zeros on the poles) for compactness and exact ring cancellation.
42. Fit the inverse on a weighted loss that emphasises the ring after note ends (where `ring` is measured).
43. Combine `eq` and the Wiener filter by a per-bin blend weight fitted on the learning pieces.
44. Make the fixed inverse two-channel (left and right separately), since the body's radiation directions differ per channel.
45. Fit the inverse on the mono sum and apply it to both channels, to test if the stereo split hurts.
46. Check the Wiener filter's tap count against the body's measured decay time per band (long taps where the body rings long).
47. Fit inverses on the scale alone, the line alone, and both, to see which learning material generalises.
48. Add a time-domain gate after the fixed inverse that cuts the residual ring 50 ms after each note end, when nuotintaja knows the note ends.
49. Use spectral flatness to detect frames where the fixed inverse amplifies noise, and fall back to `eq` there.
50. Store each fixed inverse as an impulse response, and listen to it to catch phase artefacts.

## C. Time-varying and learned gains (51–75)

51. Train `learned` with SUB=1 (no subsampling) and 1000 iterations, now that the machine load allows.
52. **Train the cascade's learned gain per family (single-bridge vs boards) instead of one model for all, since the families behave oppositely.**
53. Add the fixed inverse's own gain at each cell as a feature, so the learned stage knows how much was already done.
54. Train the learned gain to predict the residual against the fixed inverse's output in dB, clipped to ±12 instead of ±30.
55. Smooth the learned gain across frequency (3 bands) as well as time, which removes musical-noise artefacts.
56. Train a learned gain that predicts a per-band gain for the next 50 ms from the past only (causal), for a later real-time version.
57. Weight training cells by their loudness, so quiet cells don't drive the model.
58. Weight training cells by Zimtohrli's channel sensitivity (an approximate loudness weighting), to optimise what zr measures.
59. Add a second gradient-boosted model for the ring (cells after note ends) and blend by a note-end detector.
60. Train with the target clipped to the ideal gain's 90th percentile, to keep from learning outliers.
61. **Train `learned` on all pieces of 11 instruments and test on the 12th (leave-one-instrument-out), to see if a general body remover exists, and train a universal model if so.**
62. Replace HistGB with LightGBM with monotonic constraints on level features (a louder cell never gets a smaller gain).
63. Add a feature for the cell's distance in time from the last onset (from the spectral flux), since the body's share grows over a note.
64. Add a feature for each band's decay rate over the last 100 ms (the body rings at its modes' rates).
65. Add features of the input's long-term spectrum (the body's average colour as heard so far in the piece).
66. Add the cell's level relative to the same band one octave and one twelfth higher (the partials' relations).
67. Learn the gain at 1/24 octave and resample, testing whether finer frequency helps learned gains.
68. Learn the gain at 5 ms hops, for the attacks.
69. Apply learned gains with a 30 ms attack/150 ms release smoother instead of a box smoother.
70. Use the learned model's prediction uncertainty (quantile regression) to shrink gains towards 0 dB where unsure.
71. Train a second learned stage on the first's output (three stages), stopping when zr on lineA no longer improves.
72. Use iterative refinement: estimate the strings, re-run features on the estimate, re-predict.
73. Fit the learned gain to minimise zr directly via a few rounds of black-box tuning of its scale and smoothing per instrument.
74. Learn a per-instrument scale factor for the learned gain (0.5–1.5) on the tuning pieces.
75. Keep a per-instrument model and a universal model, and average their gains.

## D. Key- and note-aware inverses for the boards (76–100)

76. Repeat keyeq with the notes' partials located on the strings render, not the body render, to get clean partial positions.
77. Fit keyeq's gains from 1 s single notes per key (idea 11), where nothing else sounds, before judging on music.
78. Measure keyeq's disagreement per key as a function of the partial number, to see if it is the high partials (noise) or all of them.
79. Make keyeq's gain depend on the time since the key's attack, since a board's decay is two-stage (prompt, then aftersound).
80. Make keyeq's gain depend on the dynamic (velocity), since the hammer's spectrum and the board's drive change.
81. Combine keyeq with the learned gain: use keyeq's gain as a feature for `learned` on the boards.
82. Replace per-key partial gains with a per-key 1/12-octave gain curve (the board's response seen from that key's bridge point), smoothed across keys.
83. Model the board's response as a function of the bridge position (keys map to positions along the bridge), so neighbouring keys share structure.
84. Fit the board as a few modal shapes: gain(key, f) = Σ modes A_m(f) · φ_m(key), learned by low-rank factorisation of the key-by-frequency table.
85. **Measure, on single notes, how much of the board's response varies with the key at all; if most is shared, the fixed inverse should work on single notes, and the music's failure is elsewhere.**
86. Detect which keys sound blindly (a multipitch estimate) and drive keyeq from that instead of the score, to make it usable without notes.
87. Handle overlapping keys by mixing their gains weighted by each key's share of power in the bin.
88. **On the boards, replace the fixed-inverse first stage in the cascade with a key-aware one fitted on single notes, then the learned gain.**
89. For the piano, include the sympathetic strings (pedal) in the key set: the open strings respond to the board too.
90. For the harp, map the strings to their place on the soundboard (bottom strings near the wide end) and fit by place.
91. For the harpsichord, separate the 8' and 4' choirs, which drive the board at different bridges.
92. For the dulcimer, split the bass and treble bridges (two bridge lines on one board).
93. Learn per-key time delays: the board's response at each key's bridge point has a different group delay.
94. Fit per-key inverses on the attack only (first 50 ms), where the board's colour is heard most.
95. Use per-key inverses only for keys with enough learning data, falling back to the eq for others.
96. Make the key's gain a function of both key and the other keys held (damper up), to test the interaction.
97. Fit a bilinear model gain(key, f, t) = A(key, f) + B(f, t-since-onset), learned jointly.
98. Measure the board's response per key from pajupilli directly (an impulse at each bridge point, `PJ_BODY_OUT` inverse) as an oracle table.
99. Use the oracle table (idea 98) with the score's notes to get an upper bound for key-aware methods.
100. If the oracle bound is near the ideal ceiling, invest in blind key detection; if not, the boards need time-varying learning.

## E. Physics-informed models (101–125)

101. Fit a modal model of each body: 20–50 modes (frequency, damping, gain) from the learning pairs' transfer function.
102. Invert the modal model exactly (each mode a resonator whose inverse is an anti-resonator) and compare with the Wiener filter.
103. Fit the modal model in the bridge admittance domain (force to velocity), then add the radiation, as the physics splits it.
104. **Fit each body's modes from the strings/body pair with a high-resolution method (ESPRIT or matrix pencil on the transfer's impulse response), and use the modal inverse as the first stage.**
105. Fit the body's impulse response (2048 taps) by least squares in the time domain, and invert it with a regularised minimum-phase inverse.
106. Separate the body's response into a minimum-phase part (removable) and an all-pass part (left as is), to avoid pre-echo.
107. Model the bowed body's nonlinear top (`BODYNL`) as a level-dependent shift of the main modes, and invert accordingly.
108. Model the Helmholtz air mode separately (its frequency depends on the body's volume and f-hole area), fitted from the lowest notes.
109. Model the guitar's coupled top/air modes as a two-mode system (the 100 Hz and 200 Hz pair).
110. Model the bridge hill of violins (2–3 kHz) as a broad resonance and invert it as one shelf.
111. Use the body's modal density (rising with frequency) to choose the inverse's resolution per band.
112. Use pajupilli's own body parameters (mode tables in the source) as the inverse's starting point, then refine on the pairs.
113. Constrain the inverse to be passive (gain bounded by the body's power balance) to avoid instabilities.
114. Model the strings' coupling to the body: notes on the body's modes ring shorter (wolf notes); detect and correct the decay of such notes.
115. Use the body's directivity (pajupilli's lobes) to explain the channel differences, and invert the left and right separately.
116. Model the piano board as a plate with ribs: mode spacing and damping trends, fitted to the pairs.
117. Model the harp's soundboard as a tapered plate with a string bar: mode frequencies falling towards the bottom.
118. Model the banjo head as a membrane: tension sets its modes, which are inharmonic (Bessel zeros).
119. Model the koto's long body as a tube resonator with a sound hole.
120. Use the instrument's measured admittance from the literature (violin, guitar, cello) as a prior for the modal fit.
121. Track the body's modes over the piece (temperature and tension drift in real recordings) with a slow adaptive filter.
122. Estimate the body's modes blindly from the music (the peaks consistent across notes) for recordings without truth.
123. Use the decay of each note's partials: a partial on a body mode decays faster; the decay map reveals the modes.
124. Estimate the body's radiation efficiency curve (rising with frequency) separately from its modes.
125. Combine the modal inverse with the learned gain (the cascade with a physics first stage).

## F. Features and learning targets (126–150)

126. **Learn the target in the complex domain: predict a complex gain (magnitude and phase) per 1/12-octave cell, so phase errors of the body's ring are removed too.**
127. Learn the target as the strings' level minus the body's average colour (the eq gain), so the model learns only the time-varying part.
128. Add pitch features: the nearest pitch's frequency and the cell's distance from the nearest partial.
129. Add the cell's harmonicity (whether it lies on a partial) as a feature.
130. Add the frame's spectral centroid and its change, a body-colour indicator.
131. Add a feature for the number of notes sounding (polyphony), from a simple peak count.
132. Add a feature of the cell's phase coherence over time (body ringing is phase-coherent at its modes).
133. Add the cell's group delay as a feature (the body adds delay at its modes).
134. Add the level of the cell in the previous 200 ms after the last onset (the ring's build-up).
135. Add the instrument family as a feature, besides the instrument.
136. Add the instrument's body size (a number) so the universal model can interpolate between bodies.
137. Add the cell's frequency relative to the instrument's lowest note, not absolute.
138. Add features of the input's stereo difference (the body's radiation differs per channel).
139. Add the onset strength (spectral flux) of the frame.
140. Add each band's level 1 s back (the long-term memory of the body).
141. Use the target as a ratio in the power domain with a perceptual compression (power^0.3), matching the judge.
142. Learn a separate target for the attack (first 50 ms) and the sustain.
143. Learn the strings' spectrum directly (not a gain), and convert to gain afterwards.
144. Learn the body's contribution (body minus strings) and subtract it, instead of a gain.
145. Learn the gain's change over time (delta targets), to model the ring's decay.
146. Weight the target by the cell's audibility (masking) so inaudible cells don't matter.
147. Use the mankeli vibrato curve as a feature: vibrato makes the body's peaks visible as level wobble.
148. Use a feature for the note's string (from idea 6) on bowed instruments and guitars.
149. Prune features by importance (HistGB's permutation importance) to cut training time.
150. Test the learned model's sensitivity to input level (scale by ±10 dB) and add level normalisation if needed.

## G. Architectures (151–175)

151. **Train a small CNN on the 1/12-octave spectrogram (5 frames × 120 bands context) predicting the gain, on all pairs; compare with HistGB.**
152. Train a GRU over time per band (the body's ring is a recursion), predicting the gain.
153. Train a U-Net on log spectrograms, predicting the strings' spectrogram.
154. Train a complex-valued mask network (STFT domain), predicting the complex ratio.
155. Train a time-domain network (Conv-TasNet style) on the pairs, for the phase.
156. Train a network conditioned on the instrument (a learned embedding), one model for all instruments.
157. Train with a perceptual loss (Zimtohrli-like: per-channel loudness difference).
158. Use a small transformer over frames with the instrument token.
159. Use a differentiable modal model (DDSP-style): the network predicts modes and their inverse is applied.
160. Use a network that outputs a time-varying linear filter (dynamic FIR per frame).
161. Use a neural network on top of the cascade: the cascade's output as input.
162. Distil the network into a smaller one for speed.
163. Use mixture-of-experts: one expert per family, a gate by the instrument.
164. Use the HistGB model's prediction as an input to the CNN (stacking).
165. Use a 2D convolution over (key, time) for the boards, if notes are known.
166. Use attention over the notes (the score) for the boards: each note's partials attend to their key's gain.
167. Use a recurrent model of the board's state (energy per mode) driven by the notes.
168. Use a Kalman filter on the body's mode amplitudes, estimated from the observed spectrum.
169. Use non-negative matrix factorisation: strings' templates times body's fixed filter, fitted on the input.
170. Use NMF with a shared body filter across all notes and per-note excitation templates.
171. Use a source-filter model: excitation (harmonic + noise) times body; estimate the excitation by deconvolution.
172. Use cepstral liftering: the body's colour is the slow part of the cepstrum; lifter it off per frame.
173. Use homomorphic deconvolution per note (the excitation's cepstrum is a pulse train at the pitch).
174. Use a GAN-free diffusion model? No: too heavy; instead a small denoiser trained on the pairs.
175. Ensemble the best three methods by averaging gains in dB.

## H. Training data and augmentation (176–200)

176. Vary the body's size in pajupilli (a scale knob for mode frequencies) to train a model that generalises across instruments of one family.
177. Vary the strings' material (gut, steel) and tension in pajupilli, so the excitation changes but the body stays.
178. Vary the player (bow pressure, speed, pluck position) across renders.
179. Vary the dynamics across the range for every instrument.
180. Vary the tuning (A = 415, 440, 459) so the model doesn't learn fixed key frequencies.
181. Vary the room by rendering through kaiuton's rooms and kaiuton's removal, so the model sees its real input.
182. Add noise (−60 dB, pink) to inputs, so the model learns to leave it.
183. **Generate ten times more learning music per instrument (idea 1) and retrain the cascade; check the boards' gap first.**
184. Augment by pitch-shifting the strings signal and re-filtering by the body's measured response (synthetic pairs).
185. Augment by time-stretching the learning pairs (the body is fixed, so the pair stays valid).
186. Augment by mixing two learning pieces of one instrument (polyphony on bowed instruments).
187. Make learning pieces from real MIDI files (the strings test scores) instead of drawn lines.
188. Include idle frames (silence, the body's ring alone) in training.
189. Balance training by key, so low and high keys weigh equally.
190. Balance training by instrument.
191. Use curriculum learning: single notes first, then music.
192. Hold out whole keys (not pieces) to test key generalisation on the boards.
193. Retrain with every pajupilli body change, as part of the corpus versioning (idea 22).
194. Render with the guitar's capo and alternate tunings so the strings' positions change.
195. Render bowed instruments with mutes (the body's response changes; the model should learn mute as a case).
196. Render with pizzicato as well as arco on bowed instruments.
197. Render harmonics and open strings on bowed instruments.
198. Render the piano with una corda (a different hammer contact) and the soft pedal.
199. Render the harp with près de la table and harmonics.
200. Render banjos with different head tensions.

## I. The judge and metrics (201–225)

201. Add a per-note zr (Zimtohrli over each note's span), to see where methods fail.
202. Add a low-frequency zr (below 300 Hz) for the boom, separately.
203. Add an attack metric: the error in the first 50 ms of each note.
204. Add a metric for musical noise (the spectral flux of the output's error).
205. Add a metric for pre-echo (energy before onsets) for non-causal filters.
206. Add a metric for the strings' partial levels (each partial's dB error), the main nuotintaja need.
207. Judge the method by nuotintaja's downstream task: note matching accuracy with and without kaikukoppa.
208. Judge the level-matched distance and the unmatched one, to see whether methods change loudness.
209. Report the confidence interval of zr across pieces (bootstrap).
210. Run each method on a no-body piece (strings truth as input) to measure harm.
211. Judge on renders with the room (after kaiuton), the real use case.
212. Check zr's sensitivity: the same render twice through Zimtohrli gives 0?
213. Add a judge of the body's ring alone (cells after note ends), which `ring` approximates.
214. Plot the error spectra per instrument for the README.
215. Track all bench rows in a TSV with git hashes, as kaiuton does.
216. Make the judge level-independent per band (the colour metric), and report its weighted version.
217. Add a perceptual model of colour: the A-weighted, loudness-weighted spectral error.
218. Judge the method's latency (the filter's look-ahead).
219. Judge the processing time per second of audio.
220. Judge with the owner's ear at milestones (listening files), since ear outranks metrics.
221. Compare zr against kaiuton's zr to report the chain's total improvement.
222. Add a metric for the body's colour left on sustained notes (the steady-state spectrum error).
223. Add the ideal ceiling to every report row, as the gap to close.
224. Report per family means, not just the grand mean.
225. Add a check that the method's output doesn't clip.

## J. Polyphony, ensembles and mixes (226–250)

226. Render duets (violin + cello, guitar + piano) with both bodies on and off, as a mixed test set.
227. Apply each instrument's inverse to its own separated part (from nuotintaja's notes) and resum.
228. Use per-bin assignment: each bin to the instrument whose partials dominate, and that instrument's inverse.
229. Soft assignment: blend the instruments' gains by their share of power in the bin.
230. Train a learned gain on mixes, with the instrument mixture as features.
231. Use the string section (pajupilli's ensemble) as a test: many bodies, one family.
232. Test whether a section's averaged body response is close to one body's (the inverse may generalise).
233. Handle the piano in ensembles: key-aware inverse needs the piano's notes separated.
234. Handle the guitar in a band: the pick click and strumming.
235. Use mankeli's vibrato to separate bowed instruments in mixes (the vibrato wobbles each instrument's partials together).
236. **Build a two-instrument mix test with known notes and compare per-bin assignment (idea 228) with the plain per-instrument inverse on the whole mix.**
237. Judge on choir + organ (no body) to make sure nothing breaks on non-body instruments.
238. Judge on drum mixes: no harm to drums.
239. Learn a mix-aware gain from the mix's features plus each instrument's single gain.
240. Use the sum of per-instrument gains in power, weighted by notes' activity.
241. Handle unison doubling (two violins on one note).
242. Handle octave doubling (cello and bass).
243. Render orchestral excerpts with bodies on/off as the final test.
244. Handle mixes with unknown instruments: fall back to a universal inverse.
245. Test on the mozart40 recording blindly with nuotintaja's instrument list.
246. Separate sources with NMF before kaikukoppa, using the instruments' templates.
247. Use spatial information (pajupilli's seating, stereo) to separate instruments.
248. Remove the body only from the melody instrument in a mix, judging the melody's clarity.
249. Report mixes' zr against each instrument's solo zr.
250. Make a mix-level ceiling (ideal gains per instrument) to know the gap.

## K. The chain: kaiuton, mankeli, nuotintaja (251–275)

251. Run kaiuton before kaikukoppa on room renders and judge the strings truth without room.
252. Train kaikukoppa on kaiuton's output, not dry renders, for the real chain.
253. Train kaiuton and kaikukoppa jointly (one learned gain for both) and compare with the chain.
254. Order: kaikukoppa first then kaiuton? Test both orders.
255. Use mankeli's flattened sound as kaikukoppa's input: vibrato makes the body's peaks wobble, flattening may help the inverse.
256. Use kaikukoppa's output as mankeli's input: the body's AM wobble removed first.
257. Feed the body-free output to nuotintaja's note matching and measure the gain in matching accuracy.
258. Render nuotintaja's library templates with `PJ_BODY_OUT` too, to match body-free notes to body-free templates.
259. Match notes on body-free spectra, then re-apply the body for the final Zimtohrli comparison.
260. Use nuotintaja's notes (instrument, key, time) as kaikukoppa's key-aware input.
261. Iterate: nuotintaja's notes → kaikukoppa → better notes → kaikukoppa again.
262. Estimate the recording's body from nuotintaja's identified instrument and its library body.
263. Use kaikukoppa to estimate how far the recorded instrument's body differs from pajupilli's, and adapt pajupilli's body.
264. Export the body's estimated modes as pajupilli knobs for re-rendering the recording's instrument.
265. Make kaikukoppa a standard stage in nuotintaja's pipeline with a switch.
266. Cache kaikukoppa's models per instrument in nuotintaja's library.
267. Compare the chain's output on the mozart40 recording by ear and blind readings.
268. Use the chain's residual (input minus re-rendered) to find what neither stage explains.
269. Let kaiuton's room estimate and kaikukoppa's body estimate share a decay model (the body's ring and the room's early tail overlap).
270. Separate the body's ring from the room's early reflections in time (the body rings at its modes; the room is broadband).
271. Test kaikukoppa on pajupilli renders with each room, to see the room's effect on the inverse.
272. Use kaikukoppa's output to estimate the bow and pluck positions (the strings' spectra show comb filters).
273. Use the body-free spectra to estimate the strings' inharmonicity per note.
274. Use the body-free signal to read the dynamics (the strings' force) more directly.
275. Report the chain's total Zimtohrli steps (room, body, vibrato) in nuotintaja's README.

## L. Per instrument, listening and real recordings (276–300)

276. Bowed: separate the bridge hill and the A0/B1 modes; check which is heard most in the listening files.
277. Bowed: treat the double bass's long ring (its body rings longest) with longer Wiener taps.
278. Cello: the wolf note (near the B1 mode) needs its own handling; detect it by the strings' beating.
279. Guitar: remove the pick click as a separate transient component before the inverse (idea 13).
280. Guitar: the nylon's success (0.21) suggests fitting the steel's inverse with the click excluded from the learning pairs.
281. Piano: separate the case knocks (kept in the truth) from the board's response.
282. Piano: the una corda and pedal cases (idea 198).
283. Harpsichord: the plucks' noise (the plectrum) passes partly outside the board; detect it like the guitar's click.
284. Dulcimer: the hammers' bounce and two bridges (idea 92).
285. Harp: the low strings' long ring dominates; a per-string ring model.
286. Banjo: the head's quick decay and the cascade's success (0.06): already near done; check by ear.
287. Koto: the movable bridges (each string's bridge at a different place on the body): string-aware inverse.
288. Sitar: the jawari's buzz (nonlinear, at the bridge) must stay; render the truth with the jawari on.
289. Kalimba: the box's hole (wah effect when covered) is a player's action; treat as a time-varying body.
290. Erhu: the skin membrane body; its modes shift with the bow pressure (the skin is pressed by the bridge).
291. Make listening files for every instrument at every milestone (the owner's ear decides).
292. Ask the owner which instrument's body removal matters most for nuotintaja and prioritise it.
293. Test on real recordings of solo cello and guitar (the owner's library) blindly, with blind readings.
294. Build blind readings for body removal: the spectral envelope's smoothness across notes (the body adds the same peaks to every note).
295. Measure the consistency of the output's spectral envelope across notes: after removal, notes' envelopes should differ only by the strings.
296. Use the blind reading to tune the method's strength per recording.
297. Compare with commercial "body removal" or "resonance suppression" tools on the same pairs, as a reference.
298. Check whether pajupilli's bodies are realistic enough that the learned removers transfer to real recordings (a real cello's body pair from the literature).
299. Record a real instrument's body response (a piezo pickup on the bridge versus a microphone) if the owner has one, as a real truth pair.
300. Keep a short report per idea tried in the README, with zr before and after, so the list becomes a record.
