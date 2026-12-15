# Open questions

> For the broader per-instrument audit, recent fixes, and items waiting for listening, see
> `weaknesses.md` and `weaknesses-fixed.md`.

## Brushes for a file that names a brush set in its text?

Some files select the Standard kit by number (program 1 on channel 10) while their own text says
"GenMidiBRUSH SET". The snare is chosen like this (`src/midifile.cc`, `drumFor()` in
`src/drumkit.cc`):

- a file that selects a Brush kit (programs 41–48): brushes;
- a file with a piano and an upright bass: the brushed snare (decided 2026-11-16: "usual MIDI
  file gets the standard snare, if the midi file has a piano and upright bass then Jazz brushed
  snare");
- every other file: the stick snare.

So a file that names a brush set only in its text gets brushes if it has a piano and an upright
bass, and sticks otherwise. Should the text count too?

## What should "pedaling for the bass strings" mean on the harpsichord?

The harpsichord (`-inst harpsichord`, `research/harpsichord.md` §5.2) has the sustain pedal as a
register pedal for now: down, it adds the 4' and the 16'. The other reading, a pedal instrument
with its own strings for the bass (as Bach's circle had), is planned but not built. Which is
wanted on the pedal, and should the pedal instrument be played from the low keys, from a second
MIDI channel, or both?

## Which accordion voice for General MIDI 22?

The accordion (`-inst accordion`, `research/free_reeds.md` §10, §12) plays a French-style
musette: three 8' sets, the outer two 3.5 beats a second either side of the middle one, the
middle set in the cassotto. `PJ_ACC_BEAT` changes the beating (0: one set, dry). Should GM 22
be the musette, a drier two-set ("Italian") tuning, or a single set? Should the cassotto be on?
GM 24 is the bandoneón (8' + 4'), as the research recommends.

# Action items (2026-12-01, the session on the synth basses and the bass + lead)

Details: `research/synth_bass.md` 7-8, `research/bass_lead.md`, `research/wave_morph.md`.

## Synth basses

- [ ] Run the full test suite (`make test`; builds the scalar binary again, which is older than this work). So far only
      `leads` was run: its one failure is `fx-crystal`, below.
- [ ] Commit, when the owner asks: only this work. Parts of `src/clockosc.h`, `src/lead.*`, `src/director.*` (`bassLine`),
      `src/ensemble.cc` (`leadBassSend`), `src/midifile.cc`, the tables (`velgain`, `gmkeys`, `levels`, `gmlevels`),
      `tools/test.py`, `MANUAL.md`, `research/synth_bass.md`, `research/synth_leads.md`; other sessions' changes are in some of the same files.
- [ ] Live playing: always the full voices and polyphonic; the director's choices (full or clean, one line or polyphonic)
      need the whole part, so they are only in `-play`.
- [ ] The full or the clean voice per section instead of per part (a simple verse, a busy fill): not tried.
- [ ] The boundary between them (`PJ_BASS_CLEAN_AT` 3.5): nothing heard between 2.8 (full better) and 3.9 (no difference).
- [ ] The clean voices below key 28: Bass 2's lower should be easy, Bass 1's has an octave under. Until then low busy parts keep the full voice.
- [ ] The bass + lead's knobs on the synth basses: not built.

## Bass + lead: not yet judged by ear

- [ ] The spread of the 62 LFOs, the attack's strength, the stereo width.
- [ ] Keep its octave under? The synth basses have none now; the Bit 01 has it.

## Levels

- [x] The SoundFont level references measured again (2026-12-01; `research/gm_levels.md`, the dated section; `research/gm_compare/levels.json`).
      The fonts did not move. The piano they are all compared with rose 7.4 dB since the stored measurement, so nearly everything reads 5-8 dB low.
- [ ] Balance against the piano (the owner decides): as it is, or the grand down by some dB (part of its level was set by ear). `gmcompare.py levels --emit` is
      not to be run as it stands: it raises nearly everything 5-8 dB, clips at +15 and drops rows (the clean synth basses', `baroque-flute`'s).
- [ ] The levels are K-weighted, which hardly discounts the piano's stronger bass. A-weighted the piano's rise (C3, C4, C5, velocity 96) is 6.1 dB, not 7.3.
- [ ] 1.1 dB of the piano's rise (2026-11-28, 17:04 to 20:01) has no cause found.
- [x] `gmcompare.py levels` rewrites `research/gm_levels.md` and loses that section, even with `--report-only`. (2026-12-03: it keeps the sections between the header and "## Summary"; the lost one put back.)

## Faults found

- [x] `bottle` (GM 77), 2026-12-01: its glass wall (heard 65 dB louder than it is) howled through the room's return. The return is now low-passed under the glass's
      modes, and the glass is 38 dB up (`PJ_GLASS_DB`; the session that built it ended while trying 43). To be heard. `levels.json` still lacks its entry.
      Held in the hand by the fingertips, its base on the hand (`PJ_GLASS_HAND` 1; 0: none): the highest glass tones, the small bottles', ring least. Heard 2026-12-01: "with hand is better", kept.
      The lowest glass tone chosen by `PJ_GLASS_TUNE` (× the note; 0: as it falls, 11.3 at C2 … 14.9 at F#5), by the user's idea: 11.2, 12.8, 14.4, 17.6, 8.8 to be heard,
      then whether by the piece's mode. Built since (`PJ_GLASS_KEY` 1): each bottle an ordinary one, moved to the nearest of
      the piece's tonic x 2^N x 1.4, 1.6, 1.8, 2.2, 2.4 in minor (at most 174 c, about 11 % thickness), x 9/8 .. 19/8 (odd eighths) in major (at most 145 c); to be heard. Neighbours can share a glass tone (F minor: F4 and G4). The bottles' calibration is now deaf to the glass (it mis-set F4 at 14.4; as-is it heard it too).
- [x] `bottle` (2026-12-03: a ceiling on the glass's heard flow, `PJ_GLASS_CEIL`; seed 2 3.7, music byte-identical): fuzz seed 2 (20 s) peaks at 17 (1.9 without glass; the hand does not matter): a jug's glass at 1240 Hz after a leap from a vial 6 ms earlier.
      A third bottle taken up while the first still rings cuts that ring off (two glass banks). [2026-12-03: three banks now]
- [x] `bottle` (2026-12-03: not reproduced, twelve rising notes C2..G3 at velocity 20 and 30 all speak): soft low notes (keys under about 54) in a rising line of eight notes or more under `-play` do not speak (breath noise only); alone they do.
- [x] `choir-pad` (GM 92), 2026-12-01: rows in both level tables (18.0 + 5.4 dB), to stand as the other pads. To be heard.
- [x] (2026-12-03: `choir` and `woodwinds` 0 failed.) Failing in `choir` and `woodwinds` (2026-12-01, 11:53, these notes the same with the binary before the bottle's change; other sessions were editing the winds): choir 81 +11 c; shawm 64 silent; shehnai 63, 65, 73, 78, 79 silent.
- [ ] `voice-lead` (GM 86): no row either, but sits right (+0.1 dB).
- [ ] Other large changes in our own level since 11-23, to be looked at: electric-piano-1 -8.0 (2026-12-04: -28.3 LUFS with its trim, at the common level), taiko -4.4, electric-grand -4.0; shakuhachi +10.8, baritone-sax +6.3, flute +5.7.
- [x] `fx-crystal`: its first mode is 38 cents off (C3, C4, C5) in the `leads` test; not from this work. (Passes, run 2026-12-03: worst 1 c.)

## Carried from earlier in this session (older; not looked at again)

- [ ] Piano: the top octaves' samples and `PJ_PIANO_TOP2LOW`, to be heard.
- [ ] Jazz kick: the proposals made, to be decided.
- [ ] To be heard: the snare's tuning, the towelled kick, the kit's retuning.
- [ ] The brushes under the ride (`JazzDrumming.md`): the plainer strokes and the 2-and-4 taps; the round and the eight, kept to choose later (only with `PJ_SNARE_UNDER_RIDE=1` now); the eight's lopsided left end;
  the ballad's sweep at 50 and below; should the sweep over 150 lift too.
- [ ] Tubular bells: item 6 of `research/tubular_bells.md`'s list.
- [ ] Brass: the mouthpiece choice, the trumpet's ff tuning, soft trombone notes, a balance pass.
- [ ] Measure the kick's and the brass's levels again.
- [ ] Tests that depend on random draws or on picked seeds (`tools/test.py`). `played_notes` judges each note on one draw (`-note`, unseeded): the oboe's D4 (2026-12-03, damped x1.5) breaks there and on none of 16 seeded wanderers, where the old setting broke on 6 of 16; a note's verdict could be the share of several draws.
- [x] (Done 2026-12-02, `src/puhuja/CHANGES.md`: `nextNoise(fixedRng_)`, the old generator and the knob gone.) The noise generator in puhuja's `line.cc` (a switch to the proper one exists, `LINE_NOISE_RNG` 1, default off), against the no-home-made-RNG rule (a change needs its `src/puhuja/CHANGES.md` entry).

# Action items (2026-12-15, the singer's words after puhuja's import)

Measured with `tools/singerwords.py` on the lead voice alone (Whisper large-v3; results and renders in
`listen/1215/words/`): Gute Nacht (baritone, German) and Les roses d'Ispahan (mezzo, French), before puhuja's
import (13 Dec 19:19), the import alone (19:46) and 9d64c8c.

| | before | import alone | 9d64c8c |
|---|---|---|---|
| Gute Nacht: words heard sung | 33 % | 36 % | 33 % |
| Les roses: words heard sung | 2 % | 1 % | 2 % |

The import did not make either song less clear. Vowels sit on their beats (0 ms) and phrase ends within 8 ms of
the cut-off in all six.

## puhuja's French reader (first)

- [ ] puhuja speaking Les roses' words is heard 21 % (German: 57 %), so the sung French cannot be clearer than
  that. One line spoken: "Les roses d'Ispahan dans leur gaine de mousse, les jasmins de Mossoul, les fleurs de
  l'oranger" heard as "La rose disparaît de l'orgueil de mousse, l'éros mène mon sou, la fleur de l'orage".
  Measure which French sounds Whisper mishears (nasal vowels, liaison, the French r, the u vowel), mend them in
  puhuja itself (~/puhuja), then bring the change into `src/puhuja` with its `CHANGES.md` entry. Each fix gets a
  listening pair; the speech byte-identity check covers the other languages.
- [ ] Then the sung French against the spoken: Whisper's text of the sung voice is mostly made-up subtitles
  ("sous-titres par Jeremy Diaz"), as it gives when it hears no speech.

## The sung German

- [ ] Gute Nacht's sung words are heard 0.57 as often as the same words spoken (the tool's mark 0.70), before
  the import too. A phrase's first word 42 % sung (70 % spoken), the others 32 % (55 %).

## Left from the import (2026-12-13/14)

- [ ] The singers' intonation rows of the seven other voices (profondo, bass, tenor, countertenor, contralto,
  soprano, coloratura) are 4-41 c off at the shelf of 0 dB on today's voice (the fold coupling of e95872c came
  after their practice). Practise them as the mezzo and the baritone were (3533e1f): on one frozen worktree,
  `-singer-intonation VOICE ...`, about an hour for two voices; when they are sung again.
- [ ] English phrase variation: puhuja draws it from a home-made hash (FNV), the copy from `rng.h`. Moving puhuja
  to its own `rng.h` changes its English speech: needs puhuja's word test and a listening pair.
- [ ] About 40 failing pajupilli tests outside the singers, partly other sessions' work in progress: sort them by
  owner before fixing.
- [ ] `singer/deliveries.table` is not in git; the styles check (`tools/singerstyles.py --check`) fails in a
  fresh worktree without it.
- [ ] `tools/singerwords.py` falls over when the GPU is full (other sessions held 28 of 32 GB): run with
  `CUDA_VISIBLE_DEVICES=` for the CPU, or fall back to the CPU by itself.
