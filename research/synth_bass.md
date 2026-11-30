# Synth Bass 1 and 2 (GM 39, 40): preparation (2026-11-29)

Nothing changed yet. Corpus: the user's MIDI files (5923 different files; a part counts once though it stands in several), channel 10 left out.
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
