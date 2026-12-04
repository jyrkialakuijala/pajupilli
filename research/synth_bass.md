# Synth Bass 1 and 2 (GM 39, 40): preparation (2026-11-29)

Sections 1-4 are from before the new patches (section 7). Corpus: the user's MIDI files (5923 different files; a part counts once though it stands in several), channel 10 left out.
**[M]** measured, **[I]** our reading.

## 1. What the parts are **[M]**

| | Bass + Lead (88) | Synth Bass 1 (39) | Synth Bass 2 (40) |
|---|---|---|---|
| parts / files / notes | 207 / 185 / 90 375 | 260 / 241 / 158 786 | 211 / 198 / 97 668 |
| keys, 5 / 50 / 95 % of notes | 34 / 63 / 79 | 27 / 41 / 70 | 26 / 37 / 60 |
| notes under our lowest key | 5.9 % (36) | 5.2 % (28) | 7.9 % (28) |
| parts with any such note | 12 % | 24 % | 36 % |
| note lengths, 10 / 50 / 90 % (s) | 0.055 / 0.125 / 0.45 | 0.056 / 0.13 / 0.31 | 0.067 / 0.18 / 0.40 |
| shorter than 0.1 s | 37 % | 34 % | 23 % |
| velocity 10 / 50 / 90 % | 64 / 95 / 127 | 64 / 100 / 125 | 66 / 103 / 127 |
| parts with one velocity | 36 % | 39 % | 35 % |
| parts with pitch bends | 30 % | 10 % | 16 % |
| parts over 10 % overlapping notes | 13 % | 10 % | 15 % |
| parts over 20 % chords | 21 % | 11 % | 9 % |

Filter or portamento controllers (CC 5, 65, 71, 72, 74): none to 3 % of the parts. CC 1 (modulation) 16-35 %, CC 11 37-44 %.

GM 88 is used as a lead far more than as a bass: 98 lead lines, 43 chord parts, 40 ostinatos or sequences, 26 bass lines (median key under 48;
chords first, then bass, then short notes) **[I: the boundaries]**.

## 2. What follows **[I]**

1. **Low keys.** Keys 24-27 (C1-Eb1) come in 50 of 260 and 51 of 211 parts, lower in 13 and 25 more. Our patches stop at 28 and the mixer moves what is below an *octave up*
   (`Ensemble::fold`): a bass line jumps an octave inside a phrase. Reach down to 24, better 20.
2. **The notes are short and the LFOs slow.** At a median 0.13 s a 0.45-Hz LFO turns a twentieth of a period: the movement inside a note is small, so the
   62 LFOs show as *each note a little different* (the phases run on), like an analog's. Attack, decay and release are nearly all there is to hear.
3. **The same velocity** in over a third: what varies a line must come from elsewhere: the LFOs, the knob rider, the attack's own variation, accents on the beat.
4. **A bass line is one voice.** 10-15 % of parts overlap: monophonic, slurred (SH-101/Model D/303 ways) is a candidate, and portamento is our choice, not the file's.

## 3. Ours now **[M]**

| at key 36 | Synth Bass 1 | Synth Bass 2 |
|---|---|---|
| patch | ramp + its octave-down square (0.7), resonant filter pluck (tau 0.12) | pulse 0.3 wide x an octave square (ring), a sine, some drive |
| octave under the note re the note (32.7 Hz) | **+4 dB** | -11 dB |
| centroid velocity 40 / 100 / 127 | 60 / 78 / 92 Hz | 110 / 151 / 178 Hz |
| level after 0.25 s | -1.1 dB | -2.0 dB |

- Synth Bass 1 is mostly a 33 Hz sub: its *note* is 4 dB under. At key 28 that sub is 20 Hz: energy that is felt by few speakers and takes headroom.
- `gm_compare.md`: both hold too long and have too narrow a dynamic range (10.8 and 11.9 dB against the fonts' 16-20); Bass 1's attack measures 28 ms there, though the dry patch above peaks in 1-3 ms.
  So **where the 28 ms comes from is open**: the room, the render or the measure. Find out first.

## 4. First proposals, to be heard **[I]**

- Both on the clock oscillators of `bass_lead.md` (shared clocks, the 62 LFOs, left and right, the fundamental held), as the Bit 01 was the user's favourite **analog bass**.
  Synth Bass 1: the plain, round one (saw + triangle, a short filter pluck); Synth Bass 2: the rubbery one (narrow pulse, a resonant or a moving
  edge), kept clearly unlike Bass 1 and the bass + lead.
- A square-law velocity to the filter and level (16 dB or more from 40 to 127); a real decay; keys from 20; mono and slurred with a short glide as an option.
- Reverb and polyphony: the user decided, section 6.

## 5. To listen with

Parts and their densest 24 s: Synth Bass 1 "Blade Runner" (ch 9, 41 s, keys 36-39) and Synth Bass 2 "Crockett" (ch 2, 50 s, 26-48), "Fable" (ch 8, 113 s, 21-37: the lowest), "invisibl" (ch 3, 13 s).
Baseline renders of the present patches were made before any change (2026-11-29). Names are the files', not for publication.

## 6. Decided and built (2026-11-29)

- The user: "perhaps the director decides if the synth bass are polyphonic". `bassVoices` (`src/director.*`) reads each part's notes: the share struck within 30 ms
  of another, and the share another note joins for 0.12 s and half of the shorter. Over 2 % of either: polyphonic; else one line, as a monosynth: a key over a held one takes its voice
  (slurred under velocity 100, plucked again from it up), the next note the voice played last; chords in such a part still get voices of their own (`Ensemble::setMono`).
  Corpus (465 distinct parts, the same rule in Python): 324 have neither at all, 21.5 % read as polyphonic. `PJ_BASS_MONO` 1/0; with `-director off` polyphonic as written. Printed with `-play`. Live: not built (as before, `-poly`).
- The user: "synth bass doesn't need much reverb, perhaps 7 %". `PJ_SYNTHBASS_REVERB` 0.07 (below 0: as before), as the bass + lead's (`bass_lead.md` 8). Energy at the microphones; on a line of keys 36-48
  it was 35 and 52 % (Bass 1 and 2: the bass already went to its own small room) and is 7.0 %, loudness -0.9 and -0.7 dB K-weighted in the hall; booth factors likewise. The correction for a patch's
  spectrum (0.257 and 0.82) is measured: **measure it again when the patches are rebuilt.**
- No portamento yet: the patch's glide is 0.

## 7. The new patches (2026-11-30)

Cause of the 28 ms **[M]**: the counters run free, so the first crest of a 20-40 Hz wave falls anywhere in its period. The first 4 ms held 10-81 % of the full peak from
note to note (sd of the first 10 ms 4.1 dB on a repeated key 36). `gmcompare` measures a 1 ms power envelope, so it also reads the crest itself.
**The counter starts at the key** (`Osc::atKey`, the share of the period it starts at; < 0 free): the first 10 ms of a repeated key 36 vary by sd 0.46 dB (Bass 1; 4.1 before), Bass 2 1.9 (2.9 before; most of it a file's very first note, and the wandering edge). `PJ_OSC_ATKEY=0`: free.

- **Bass 1**: one counter's saw (0.6) and its folded triangle (1.0; the 62 LFOs, left and right, the fundamental held as `bass_lead.md`), begun with the key; a second saw (0.14)
  4 c up on its own clock for the movement (0.25 scattered the levels by 2 dB, which hid the velocity steps); a short filter pluck (cutoff -13, envelope 1.9, decay 0.18 s).
- **Bass 2**: a pulse (42 % under a soft key, 20 % a hard one, its edges wandering by 0.06) and the folded triangle on one clock, begun with the key half way (where both are up: at the counter's zero
  they cancel partly); a resonant filter (1.25) that opens a little after the amplifier; a 25 ms glide on a slur.
- **No octave under the note**: keys from 20 (26 Hz: 13 Hz under that was the old sub at +4 dB). Both have the range 20-67.
- The moved edge of a pulse (`warp`, `pwm`) moved its fundamental's phase, and so its pitch: -16 c at key 20. Now both edges move, about the middle of the part that is up: <= 3 c.
  (Only Osc::warp and pwm changed, default elsewhere: bass + lead byte-identical.)
- Level: the patches' output gain set by the dry loudness of keys 36-57 against the old ones' (BS.1770); the trims kept. In the keyboard probe both were 8-10 dB under the fonts' reference, the old patches too
  (9.1 and 9.2 without the 7 %); the new ones are 8.6 and 8.8: the mix as it was, not the fonts. **Cause (2026-12-01, `gm_levels.md`): the piano they are compared with rose 7.4 dB; the fonts did not move, the basses' trims are unchanged.**
- Velocity: the gain curve fitted K-weighted (keys 31-55, dry), not A-weighted as the tool does (a bass hardly counts in A, and Bass 2 came out 10 dB too flat): 16.6 and 17.0 dB from 40 to 127 (GM 16.7).
- Decay over 0.05-0.95 s: 7 (Bass 1) and 4-7 (Bass 2) dB (was 2); release as before.
- Reverb shares at 7.0 % in the hall and studio: factors c 1.064 (booth 0.432) and 0.862 (booth 0.461).
- Keyboard evened with `gmcompare`'s method by hand for these two only (shape rms 1.6 -> 0.9, 1.5 -> 0.7 dB).
- Tuning <= 3 c over the range, DC under 0.2 % of the peak. Old fault still in the tree: `fx-crystal` (38 c).
- Not done: the knobs of the bass + lead on these.
- **Heard (2026-12-01)**: old against new on the Emerson, Lake & Palmer part (Bass 1): the new one "sounds better"; kept. Bass 2: section 8. Key-started against free counters (Blade Runner): the key-started "is probably better"; kept.

## 8. The full voice or the clean one (2026-12-01)

- The user, after the old / new pairs: "new is better for simpler bass lines with repeated notes, whereas old can be better if bass lines are complicated and the cleanliness of the bass helps in keeping things simple".
- Both kept: the new patches are the default; the old ones are `synth-bass-1-clean` and `synth-bass-2-clean` (patch, velocity, key and level tables and reverb factors of before; byte-identical to the old renders).
- `bassLine` (`src/director.*`) chooses once per part. Score = the share of notes whose name differs from the note before (an octave is the same note) x the mean number of different names in 8 notes.
  Clean from 3.5 (first 2.2), with 1.2 changes a second at least (a slow wide line is not crowded). `PJ_BASS_CLEAN_AT`, `_RATE`; `PJ_BASS_CLEAN` 1 / 0 forces; `-director off`: never. Printed with `-play`. Live: not built.
- The excerpts **[M]**: Emerson 0.06, Crockett 0.09, Fable 0.12 (octaves), Always 0.16, Invisible 0.38 and 0.50; Blade Runner 2.32. Corpus (440 parts of 24 notes or more, the same rule in Python): 9 % busy (21 % at 2.2).
- The clean ones end at key 28 (below, Bass 1's octave under is 20 Hz and less): a part with over 2 % of its notes lower keeps the full voice, so 8.6 % are clean (17.7 % at 2.2).
- **Heard (2026-12-01)**, full against clean, whole mixes: "clean seemed better in all of them, perhaps with blade runner 'full' was better, the same for busy-vogue, for the Peter Gunn, no big difference, for the corea and prerogative, the clean bass better".
  So Corea 5.1 and Prerogative 5.1 clean, Criticize 4.0 clean (not named, of "all"), Peter Gunn 3.9 level, Vogue 2.8 and Blade Runner 2.3 full. The boundary 3.5, between. The clean mix of Blade Runner was 1.8 dB louder and still lost, that of Criticize 1.2 dB quieter.

## 9. The clean voices from key 20 (2026-12-04)

- They stopped at key 28 (the compass in `src/lead.cc`), and a lower key was played an octave up (`Ensemble::fold`); the
  director kept the full voice for a part with over 2 % of its notes under 28. Nothing else stopped them: rendered below
  28 their circuits carry on as above.
- Now both from key 20, as the full ones. **[M]** `-scale`: tuned within 1 c (Bass 1 clean; the tracker reads its
  octave under, as above 28) and 3 c (Bass 2 clean) over 48 keys; the level of keys 20-27 within 0.6 dB of 28-31 (plain
  rms, the notes held); A-weighted the usual rise with pitch, +0.2 to +0.6 dB a key; the largest sample 0.17 at key 20
  against 0.155 at 28 (Bass 1 clean's octave under at 13 Hz takes 0.7 dB more headroom). The director's "low notes" now
  count keys under 20.
- `PJ_SYNTHBASS_CLEANLOW=0`: from 28, as before (bit for bit).

