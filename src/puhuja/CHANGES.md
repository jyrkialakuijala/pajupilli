# puhuja in pajupilli: the record of changes

These files are a copy of puhuja's sources (the speech synthesizer: `puhuja.h`), brought in
so that pajupilli's lead singer can be built on it. The copy lives here and may be changed here
for singing. Every change is to be carried back into the puhuja project later, natively, so:

**Every change to a file in this directory gets an entry below, with its motivation**: what
singing needed that the speech synthesizer did not do, what was changed and where, and how it
was judged (a measurement, or by ear). An entry is written in the same commit as the change.
A change with no entry here is a mistake.

## Where the copy came from

- Project: puhuja (Apache License 2.0: `LICENSE`; the English pronunciation table derives from
  the CMU Pronouncing Dictionary: `LICENSE-CMUDICT`). Both projects have the same sole author.
- Commit: `b723192576763eb89e9b860ea5275bf335954ff7` (2026-11-25), "The chirp fix on:
  LINE_X_ARTIC_CLOSE_WAIT 2, LINE_X_ARTIC_DORSUM 0.76, ...". The working tree's sources were
  at that commit (its uncommitted changes were in the Makefile and two tools, not copied).
- Files: every source of the `puhuja` binary but `main.cc` (its command line): `puhuja.cc/.h`,
  `prosody.cc/.h`, `larynx.cc/.h`, `grid.cc/.h`, `block.cc/.h`, `string.cc/.h`, `folds.cc/.h`,
  `line.cc/.h`, `tract.cc/.h`, `english.cc/.h`, `english_data.inc`, `english_shape.inc`,
  `filters.h`, `params.h`, `tuned_defaults.h`, `fastmath.h`.
- Unchanged at the copy: byte for byte the upstream files.
- Brought up to date 2026-11-27 (the author: "bring in the recent speech improvements from puhuja"): the
  sources are now those of puhuja's commit `be11668b16c421eba727ac3d7c73668f80582e73`, byte for byte. That
  commit is b723192 with puhuja's work since (the vectorized string folds and line coefficients, ab1ddd3; an
  unstressed k's shorter puff, 7274f9f; the yielding wall behind a voiced closure let go without a pop, cbe0543
  and d7f52f7; a k or g released into s at the s's own place, c9efd86) and every change recorded below, merged
  in there three ways. Checked here before taking it: merging each file of this copy with upstream's (base
  b723192) gave upstream's file exactly, but for the indentation of three lines in folds.h; nine files changed
  (folds.h, larynx.cc/.h, line.cc/.h, puhuja.cc/.h, string.cc/.h). The singers on a song measure as before
  (soprano and baritone: pitch, cleanliness and partials the same to 0.2 dB). The entries below remain the
  record of why each singing change exists; none of them is a difference from upstream any more.
- Brought up to date 2026-11-28 (the author: "let's copy parameter adjustments from puhuja"): puhuja's commit
  `1ddefe6` ("Knob search deployed, both voices": 120 defaults changed in english.cc, line.cc, puhuja.cc,
  string.cc and tuned_defaults.h, chosen by a search on speech and approved by the author's ear on speech).
  Motivation: the singers stand on the speech model, and the author wants its current tuning under them.
  english.cc, line.cc, string.cc and tuned_defaults.h were byte for byte be11668's here and are now 1ddefe6's;
  puhuja.cc (which holds the tall mouth of 2026-11-27, not yet upstream) was merged three ways without a
  conflict; puhuja.h did not change upstream. Upstream's uncommitted work (line.cc, line.h, string.cc) was not
  taken. The copy now differs from 1ddefe6 only by the tall mouth (puhuja.cc, puhuja.h). The singers'
  practised data (src/singer_data.h) was learned on the earlier defaults.
- Brought up to date 2026-11-30 (the author: "let's bring these improvements to puhuja and pajupilli"): the 12
  parameter changes of puhuja's commit `d852b8a` ("Greedy search 3 deployed": EN_AA_PRE_VLESS, LINE_AW_GLIDE_FROM,
  LINE_AY_GLIDE_TO, LINE_CAV_13_FA, LINE_DH_AC, LINE_HF_BW_F, LINE_NG_AN, LINE_OW_END_LIPL, LINE_UW_XC, LINE_V12_WC,
  LINE_V6_AOR, SPLAN_BORROWEDW, each about 5 %), and nothing else of it: puhuja's thickening defaults (STRING_BULGE 1
  since its d3a1995) stay out, so a singer whose setFoldBulge share is < 0 stays without it. Motivation: the
  singers stand on the speech model, and the author wants its current tuning under them. Files: english.cc, line.cc,
  puhuja.cc, tuned_defaults.h. Judged by: puhuja's search on speech (not an independent gate); the singers have not
  been measured or heard with it, and their practised data (src/singer_data.h) was learned before it.
- Three more 2026-11-30 (the author: "copy over more puhuja parameter changes"): the next three steps the same
  search accepted after `d852b8a`, from its list of accepted values (puhuja's ref/opt/greedy/g3.best.params, steps
  13 to 15): LINE_CAV_12_FA -0.416063333 -> -0.395260172 (tuned_defaults.h), LINE_W_VOT 1.0151839 -> 0.964424734
  and SPLAN_ER_PLACE_W 1.0066969 -> 0.956362093 (puhuja.cc), each x0.95. Not yet a commit of puhuja's: they stood
  uncommitted in its deployment worktree with the same values. The step the search was still trying
  (SPLAN_GLIDE_END) is left out. Motivation as above. Judged by: puhuja's search on speech (each step accepted on
  its dictionary and pairs counts; not an independent gate, not heard); all fifteen values of the list checked
  against this copy. The singers have not been measured or heard with it; their practised data was learned
  before it.
- Twenty-two more 2026-12-01 (the author: "copy most recent puhuja knob-adjustment improvements over to pajupilli"):
  the knob values of puhuja's five commits after `e8739dd`, to `be79952` (each knob about 5 %, the greedy searches 3
  and 4 on speech, each made puhuja's default by the author): `e1d7497` STRING_FSMOOTH, LINE_CAV_11_HL,
  LINE_K_BURST_A, LINE_H_OPEN_MIX, LINE_TH_SHAPE; `71ebff0` LINE_BURST_AREA_SIB (twice), STRING_SMOOTHMS,
  LINE_AH_LIPA, LINE_CAV_1_HL, LINE_PL2_MIX_K, LINE_INIT_TH_FRIC, LINE_NG_PRE_WC; `9d893ec` LINE_IHS_W,
  LINE_OW_RAMP_SPLIT, LINE_CAV_14_FL; `5c4a950` LINE_CAV_0_FL, LINE_POST_JET_MIX, LINE_V0_WC, LINE_JH_INIT_FRIC_AG,
  LINE_T_SLIT_AC_X, LINE_ZH_RE_SCALE; `be79952` GAP_PS_DB. Nothing else: the thickening defaults (STRING_BULGE 1) stay
  out as before, and puhuja's uncommitted work (line.cc, line.h, string.cc) was not taken. The three steps of the entry
  above are puhuja's `e8739dd` by now. Files: puhuja.cc, string.cc, tuned_defaults.h. Motivation as above. Judged by:
  puhuja's searches on speech (an independent gate only of the steps up to e1d7497: dictionary +171 / +238, pairs -22 /
  +51 in two word orders; several later steps within the noise; GAP_PS_DB heard on speech: "newgap is great"). Checked
  here: all values of puhuja's g3 and g4 lists are in this copy, and Kennedy's first line is byte-identical to puhuja
  be79952 with STRING_BULGE 0, both voices. The singers have not been measured or heard with it (STRING_FSMOOTH does
  not reach them, their closure is plain; STRING_SMOOTHMS does); their practised data was learned before it.
- 944 more 2026-12-05 (the author: "copy over puhuja parameter changes into pajupilli"): the knob values of puhuja's
  `cfef3e8` (2026-12-04, "Forced-choice knob search, pass 1 deployed, both voices": 954 of its 1230 pool knobs visited
  one at a time, each moved x1.02 or /1.02 to the better side on 2490 words and the Kennedy similarity; 944 moved;
  made puhuja's default by the author), applied as its patch against `ba3e3b8` (one hunk of string.cc by fuzz: its
  context is this copy's own comment on the thickening). Files: english.cc, larynx.cc, line.cc, puhuja.cc, string.cc,
  tuned_defaults.h (73 values updated, 8 added). Nothing else: puhuja's `ba3e3b8` (speed: the line's 1/a and sqrt(a)
  glided, the wall flow's partial sums; code, changes the last bits) is not taken, nor its uncommitted work; the
  thickening defaults (STRING_BULGE) stay out as before. Checked here: every one of the 944 knobs equals cfef3e8's in
  this copy; the only knobs differing from cfef3e8 are this copy's own (STRING_BULGE, STRING_BULGE_HZ and its @f,
  LINE_NOISE_RNG). Motivation as above: the singers stand on the speech model, and the author wants its current
  tuning under them. Judged by: puhuja's search on speech (its checks against the start within the noise, +-90 words;
  not an independent gate). Here: the lead singer's tests pass (`lead_singer`); a scatted line (voice-lead) 0.4 dB
  quieter over 17 s; the choir (voice-oohs) byte-identical, its singers not on these knobs. Not heard; the singers'
  practised data was learned before it.
- 296 more 2026-12-06 (the author: "copy over the knobs from puhuja"; 1 of them new): the values of puhuja's `d2ff296`,
  `38b0b2b` and `75a1fac` (2026-12-05/06, "Forced-choice knob search, pass 2", knobs 1-152 and 153-306, both
  voices, x1.06 or /1.06 to the better side, kept when both sides scored 75 or more under the current value;
  LINE_TH_X and LINE_D_X put back; each made puhuja's default by the author), applied as one patch from `cfef3e8`
  to `75a1fac` (one hunk of string.cc by fuzz: its context is this copy's thickening line; one hunk of
  tuned_defaults.h by hand, RED_S_P_V and RED_S_P_W: its context is upstream's STRING_BULGE_HZ@f). Files:
  english.cc, larynx.cc, line.cc, puhuja.cc, string.cc, tuned_defaults.h. Nothing else: puhuja's `8ceb91d` (the
  nose in two passages, code, on by default there), `d638a4d` (comments only) and `470c02e` (its search tools)
  are not taken; the thickening defaults stay out as before. Checked here: of the 3773 knobs in puhuja's
  75a1fac every one equals this copy's but this copy's own (STRING_BULGE, STRING_BULGE_HZ and its @f,
  LINE_NOISE_RNG, the tall mouth's LINE_TALL_*). Motivation as above. Judged by: puhuja's search on speech
  (after 300 knobs, against cfef3e8: dictionary +173, pairs -42, noise about +-65; not an independent gate).
  Here: the lead singer's tests pass but one. The sung G4 of the test's line in thirds (contralto) is 3 dB
  louder, its fundamental 5 dB weaker, and the floor between its harmonics near the fundamental 19 dB under it
  (30 before): with PJ_SINGER_HARMONY=0 the unsung E-flat 4 reads -19.8 dB against the G4 (-29.1 before; the
  test asks -20), its pitch track the same to 1 c. Heard (the line alone, old against new): "they sound the
  same or new a little better" (2026-12-06): kept. The test now asks what it meant: no E-flat 4 standing 20 dB
  over the voice's floor round it (sung 46 dB, unsung 2.4 dB; 3.7 before).
- 177 more 2026-12-06 (the author: "bring new parameters from puhuja to pajupilli"): the values of puhuja's `ab78ec4`
  ("Forced-choice knob search, pass 2, knobs 307-487 deployed, both voices": x1.06 or /1.06 to the better side,
  every reference voice of the Kennedy distance weighted the same from knob 308; 177 moved, 4 stayed; each made
  puhuja's default by the author). The patch does not apply on its context here (its parent holds the two-passage
  nose and the comment changes, not taken), so the values were copied by name: each changed knob's old value in
  `470c02e` checked equal to this copy's before it was replaced (four of them stand two or three times, all
  replaced). Files: english.cc (10), larynx.cc (1), line.cc (9), puhuja.cc (146 names, 153 places), string.cc (1),
  tuned_defaults.h (10). Nothing else: `8ceb91d` (the nose in two passages, LINE_NASAL_SPLIT and its four
  asymmetry knobs) stays out as before; ab78ec4 says its renders with LINE_NASAL_SPLIT 0 are those the search
  scored, which is how this copy runs. Checked here: of the 3778 knobs in puhuja's ab78ec4 every one equals this
  copy's but this copy's own (STRING_BULGE, STRING_BULGE_HZ and its @f, LINE_NOISE_RNG, LINE_TALL_*) and the five
  of the nose split. Motivation as above. Judged by: puhuja's search on speech (after 400 knobs against cfef3e8:
  dictionary +317, pairs -80, total +237, noise about +-65; not an independent gate). Here: the lead singer's
  tests all pass (with PJ_SINGER_HARMONY=0 the unsung E-flat 4 +4.1 dB over its floor, was +2.4). A scat line
  with thirds, old against new: 0.3-0.4 dB louder, peak 0.86 -> 0.91. Heard: "sounds very good" (2026-12-06): kept.
- Brought up to date 2026-12-07, code and knobs (the author: "integrate puhuja changes again"): the sources are now
  puhuja's `33675d2`, merged with this copy's own changes. Taken: the speed work (`ba3e3b8`: the line's 1 / a and
  sqrt(a) gliding with the areas, the wall flow in 16 partial sums, the folds' lane sums as a tree), the nose in two
  passages (`8ceb91d`, LINE_NASAL_SPLIT 1) and its tree of air cells (`a8dc730`, LINE_NTREE 4, "new2" by the
  author's ear), the comments of `fb02316` and `d638a4d` (references named only in benchmarking.md), the generator
  port of `5a4de93` (its rng.h is this copy's byte for byte) and the knobs 488-517 of `33675d2` (29 moved; searched
  with the nose split and, from 501, the tree: the earlier knobs were searched without them). How: a three-way merge
  of each file, the base `be11668` (the last code taken) with every knob set to this copy's value, so that only this
  copy's own changes could meet upstream's. They met in 14 places, all resolved for this copy's own: the plain
  closure (folds.h, larynx.cc/.h, puhuja.cc/.h, string.cc), the thickening off (STRING_BULGE 0, STRING_BULGE_HZ 600,
  no STRING_BULGE_HZ@f: upstream's d3a1995 is still not taken), the frication noise from rng.h alone (line.cc/.h:
  upstream keeps its first generator by default, LINE_NOISE_RNG 0, a hand-made one this project does not use), and
  one comment (string.cc: upstream's wording, this copy's "off at 0"). Upstream moved `nasalScale_ = nasalScale` in
  VocalTractLine::init; the merge took that as is. Checked: of 3787 knobs in puhuja's 33675d2 every one equals this
  copy's but this copy's own (STRING_BULGE, STRING_BULGE_HZ, its @f, LINE_NOISE_RNG; LINE_TALL_* this copy's only);
  every file equals upstream's but for this copy's own changes. Motivation as above: the author wants upstream's
  speech model under the singers. Judged by: puhuja's search on speech (after 500 knobs on the new nose against
  cfef3e8: dictionary +131, pairs -130, total +2, noise about +-65: the nose not yet better there by the score, the
  author's ear chose it) and, here, the lead singer's tests (all pass; the harmony-off E-flat 4 +8.5 dB over its
  floor). A singer's render costs 17 % more (8.5 -> 9.9 s user for a 17 s line; upstream: the split about +15 %).
  A sung line, old against new: the levels the same to 0.1 dB, the bands within 0.2 dB (scat, no nasals; the
  difference signal -4.7 dB); words full of m, n and ng the same. Heard (a line of words full of m, n and ng, old
  against new, with the tree alone off, the split alone off, both off): "after has more nasality feeling in them";
  "more nasality is probably ok here, let's pretend it is ok for now" (2026-12-07): kept, the nose as upstream's.
  Of the five (old, new, no tree, no split, the old nose with the new knobs): "puhuja-nose-words-after.wav is
  best": the full new nose, split and tree.
  If it is to go for the singers alone: LINE_NTREE 0 and LINE_NASAL_SPLIT 0 rendered as puhuja-nose-words-*.wav.
- 29 more 2026-12-07 (the author: "bring the new "knobs" parameters from puhuja to pajupilli"): the values of
  puhuja's `33675d2` ("Forced-choice knob search, pass 2, knobs 488-517 deployed, both voices": 29 moved, 1
  stayed; made default by the author). Copied by name as before: each changed knob's old value checked equal to
  this copy's (all 29 found once) before it was replaced. Files: english.cc (2), puhuja.cc (24), string.cc (1),
  tuned_defaults.h (2). Not taken: `a8dc730` (the nose as a tree of air cells, LINE_NTREE, on by default
  upstream) and the nose split; note that knobs 488-500 were searched with the nose split on and 501-517 with the
  nose tree too, so here, without either nose, they act on a voice the search did not score. Motivation as above.
  Judged by: puhuja's search on speech (after 500 knobs against cfef3e8 on the split + tree: dictionary +131,
  pairs -130, total +2, noise about +-65). Here: see the lead singer's tests and listening below. (Correction: the
  sync above, the same day, brought the nose split and tree in with these knobs, so they act on the voice the
  search scored; the values here are the same.)
- Brought up to date 2026-12-07 again (the author: "bring the German and Italian languages from puhuja to
  pajupilli"): the sources are now puhuja's `6bbd096`, merged three ways on `33675d2` with this copy's own changes
  (no conflicts). New files: `langreader.cc/.h` (the reader for Italian, French and German: the Wiktionary lexicon
  with letter rules, numbers, abbreviations, each language's synth settings), `it_data.inc`, `fr_data.inc`,
  `de_data.inc` (their compressed tables), `inflate.h` (a raw-deflate decoder for them). Changed: puhuja.cc/.h (the
  IPA sounds French, German and Italian add, `9f62a23`: ç x χ ʁ ʁ̞ ɣ ɥ ʏ ɐ ɲ ʎ, the affricates, nasal vowels,
  the tapped trill, the marks for length, non-syllabic, raised and advanced; Italian `7e2898d`, German `7572538`,
  `3020696`, `f7c7ad2`, French `ed6ee08`, `464edc3`), english.cc and others (the knobs 518-604 of `6bbd096`, 87 moved).
  French comes in with the others (one reader); pajupilli's singer uses all three (French from the same day: its mute
  e sung where the music gives it a note, in pajupilli's src/lyrics.cc, not here). Checked: of the 3836 knobs every one
  equals this copy's but this copy's own (as before); the new files hold no hand-made random numbers. Motivation:
  pajupilli's singer reads German and Italian lyrics by spelling rules of its own (src/lyrics.cc); puhuja's readers
  know the words. Judged by: puhuja's dictionary tests on speech (Italian 65.4 % of the 2000 frequent words heard
  right, German 50.4 %); here the lead singer's tests pass, and a German and an Italian line sung (see the next
  entry's use). Heard: French, old spelling rules against the reader: "singer-fr-after is better" (2026-12-07); German
  and Italian the same way: "they are also good". Kept, on by default.
- 98 more 2026-12-07 (the author: "bring new knobs values from puhuja"): the values of puhuja's `d968070` and
  `cf79e3f` ("Forced-choice knob search, pass 2", knobs 605-665 and 666-702, both voices; made default by the
  author), copied by name from `6bbd096`: each changed knob's old value checked equal to this copy's first (all 98).
  Files: english.cc (3), line.cc (3), puhuja.cc (81), tuned_defaults.h (11). Nothing else changed upstream in the
  sources. Checked: of the 3836 knobs in cf79e3f every one equals this copy's but this copy's own. Motivation as
  above. Judged by: puhuja's search on speech (not an independent gate). Here: the lead singer's tests pass; a line
  full of m, n, ng and the German line sung, old against new: the levels within 0.1 dB, the difference signal -1.3
  and -2.2 dB under them. Heard (both lines, old against new): "knobs are ok" (2026-12-07): kept.
- 49 more 2026-12-08 (the author: "copy puhuja knob changes to pajupilli"): the values of puhuja's `191ac4c`
  ("Forced-choice knob search, pass 2, knobs 703-753 deployed, both voices"; its message counts 51 moved, its diff
  changes 49 values), copied by name from `cf79e3f`: each changed knob's old value checked equal to this copy's first
  (all 49; LINE_AH_W stands twice, both changed). Files: line.cc (1), puhuja.cc (42 knobs, 43 places), string.cc (1),
  tuned_defaults.h (5). Nothing else changed upstream in the sources. Checked: of the 3799 knobs in 191ac4c every one
  equals this copy's but this copy's own (STRING_BULGE, STRING_BULGE_HZ). Motivation as above. Judged by: puhuja's
  search on speech (not an independent gate). Here: the lead singer's, sing_line's and voice_oohs's tests pass; the
  German line and the m/n/ng line sung, old against new: levels +0.15 and -0.17 dB. Listening:
  `listen/1208/knobs753-{de,nasal}-{before,after}.wav`. Heard: "this is good" (2026-12-08): kept.
- 47 more 2026-12-08 (the author: "copy the latest knobs from ~/puhuja"): puhuja's deployment of knobs 754-800
  ("force2-754-800", forced-choice pass 2; ref/opt/HISTORY.md 2026-12-08T09-45), not yet a commit of puhuja's: the
  values standing uncommitted in its sources at 09:45 on top of `191ac4c`, its pops check still running then. Copied by
  name, each changed knob's old value checked equal to this copy's first (all 47). Files: english.cc (7), line.cc (2),
  puhuja.cc (36), tuned_defaults.h (2). Checked: of the 3799 knobs in puhuja's sources every one equals this copy's but
  this copy's own (STRING_BULGE, STRING_BULGE_HZ). Motivation as above. Judged by: puhuja's search on speech (not an
  independent gate). Here: the lead singer's, sing_line's and voice_oohs's tests pass; the German line and the m/n/ng
  line sung, old against new: levels -0.09 and +0.12 dB. Listening: `listen/1208/knobs800-{de,nasal}-{before,after}.wav`.
  Heard: "they are ok after" (2026-12-08): kept. Puhuja committed it unchanged as `0f54abf` (the copy's knobs checked equal to it). Should puhuja revert or change the deployment before committing it, this entry follows it.
- 69 more 2026-12-08 (the author: "copy the latest knobs from ~/puhuja"): the values of puhuja's `17750ae` ("Forced-choice
  knob search, pass 2, knobs 801-869 deployed, both voices"), copied by name from `0f54abf`: each changed knob's old value
  checked equal to this copy's first (all 69). Files: english.cc (4), puhuja.cc (54), string.cc (1), tuned_defaults.h
  (10). Checked: of the 3799 knobs in 17750ae every one equals this copy's but this copy's own (STRING_BULGE,
  STRING_BULGE_HZ). Motivation as above. Judged by: puhuja's search on speech (not an independent gate). Here: the lead
  singer's and sing_line's tests pass; voice_oohs's "a slower onset than the aahs" fails (oohs 125 ms, aahs 127 ms) with
  the old knobs as with the new: the other sessions' work in the tree, not these. The German line and the m/n/ng line
  sung, old against new: levels +0.35 and -0.10 dB. Listening: `listen/1208/knobs869-{de,nasal}-{before,after}.wav`.
  Not heard yet.
- 14 more 2026-12-09 (the author: "copy knob values from puhuja"): the values of puhuja's `97038d8` ("Forced-choice
  knob search, pass 2, knobs 870-883 deployed, both voices"), copied by name from `17750ae`: each changed knob's old
  value checked equal to this copy's first (all 14, each standing once). Files: english.cc (EN_DOWNSTEP), line.cc
  (LINE_ORAL_WALL_X), puhuja.cc (11: LINE_V0_ALIP, LINE_V14_LLIP, LINE_V15_ALIP, LINE_ONSET_KICK_AG, LINE_VQ_3_ALIP,
  LINE_VQ_10_AOR, LINE_VQF_4_FA, LINE_VQF_STR_X, LINE_L_CODA_APH, TRANS_W_RAMP, LINE_F_RAMP0), tuned_defaults.h
  (LINE_CAV_12_FL). And two that the sync to `191ac4c` (2026-12-08) missed, which is why its diff seemed to change 49
  values against the message's 51: kSentenceBreathScale 1.0733879 -> 1.0126301 and kParagraphBreathScale 1.32277724
  -> 1.40214387 (puhuja.cc), knobs named in mixed case, which the comparison of the earlier syncs did not read (it
  took capitals only; it reads every name now, and no other knob was hidden by it). Not taken: everything else
  between `17750ae` and `97038d8`, which is code (the readers for Spanish, Portuguese, Russian, Estonian, Latin,
  Japanese, Mandarin, Arabic, Hindi and the African languages with their new IPA rows and 51 new knobs, the trill
  next to a stop `f78daba`), and puhuja's uncommitted work (the head's resonances, here already). Checked: of the
  knobs in 97038d8 that this copy holds every one equals this copy's but this copy's own (STRING_BULGE,
  STRING_BULGE_HZ). Motivation as above. Judged by: puhuja's search on speech (no check there since the one after 800
  knobs; not an independent gate). Here: the lead singer's and sing_line's tests pass; voice_oohs's "a slower onset
  than the aahs" fails as before these knobs (oohs 125 ms, aahs 127 ms; the choir is not on them). The German line
  and the m/n/ng line sung, old against new: levels +0.03 and +0.25 dB. Listening:
  `listen/1209/knobs883-{de,nasal}-{before,after}.wav`. Not heard yet.
- 58 more 2026-12-09 (the author: "copy knobs from ~/puhuja/"): the values of puhuja's `8725fe2` ("Forced-choice knob
  search, pass 2, knobs 884-941 deployed, both voices"; 58 moved; its check after 900 knobs: dictionary +509, pairs
  +70, total +579 words against the start), copied by name from `bce2c7f`: each changed knob's old value checked
  equal to this copy's first (all 58; GAP_PS_DB stands twice, both changed). Files: english.cc, line.cc, puhuja.cc,
  string.cc (STRING_KAPPA), tuned_defaults.h. Nothing else: puhuja's `c2c16da` (the head's resonances) is this copy's
  already, `bce2c7f` is its search tools, and its uncommitted LINE_LEN_GLIDE and LINE_VELUM_GLIDE (line.cc/.h, off
  by default) are not taken. Checked: of the knobs in 8725fe2 that this copy holds every one equals this copy's but
  this copy's own (STRING_BULGE, STRING_BULGE_HZ). Motivation as above. Judged by: puhuja's search on speech (not an
  independent gate). Here: the lead singer's and sing_line's tests pass; voice_oohs's onset check fails as before.
  The German line and the m/n/ng line sung, old against new: levels +0.07 and -0.33 dB. Listening:
  `listen/1209/knobs941-{de,nasal}-{before,after}.wav`. Not heard yet.
- 65 more 2026-12-09 (the author: "copy new knob values from ~/puhuja/"): the values of puhuja's `a84f210`
  ("Forced-choice knob search, pass 2, knobs 942-1006 deployed, both voices"; 65 moved; its check after 1000 knobs:
  dictionary +414.5, pairs -209.5, total +205 words against the start, after 900 +579: knobs 901-1000 likely cost
  pairs), copied by name from `8725fe2`: each changed knob's old value checked equal to this copy's first (all 65).
  Files: english.cc, line.cc, puhuja.cc, string.cc, tuned_defaults.h. Nothing else changed upstream in the sources
  (its uncommitted LINE_LEN_GLIDE and LINE_VELUM_GLIDE still not taken). Checked: of the knobs in a84f210 that this
  copy holds every one equals this copy's but this copy's own (STRING_BULGE, STRING_BULGE_HZ). Motivation as above.
  Judged by: puhuja's search on speech (not an independent gate; its own check says this stretch lost on pairs).
  Here: the lead singer's and sing_line's tests pass; voice_oohs's onset check fails as before. The German line and
  the m/n/ng line sung, old against new: levels -0.6 and 0.0 dB. Listening:
  `listen/1209/knobs1006-{de,nasal}-{before,after}.wav`. Heard: "sounds ok" (2026-12-09): kept.
- 38 more 2026-12-10 (the author: "copy puhuja knobs here"): the values of puhuja's `a423571` (knobs 1007-1033 and
  LINE_V0_APH probed down: 26 moved), `3ab22a6` (knobs 1034-1038 and LINE_V0_APH further down: 9 moved; LINE_V0_APH
  0.800 -> 0.656 -> 0.619, -23 % from its start, its leash widened to 0.3 on the owner's word) and `09815b1` (knobs
  1042-1045: kLungPressureSpent 0.821 -> 0.774, LINE_H_OPEN_MIX 0.358 -> 0.337, LINE_VQF_12_AOR 0.201 -> 0.213),
  copied by name, in order: each changed knob's old value checked equal to this copy's first (all 38). Files:
  larynx.cc, line.cc, puhuja.cc, string.cc, tuned_defaults.h. Not taken: `b64fa38` (puhuja's nose drawn on seed 2
  by default: this copy draws each voice its own nose, 2026-12-07), and the ports from this copy (`ffd6f92`, `d64219d`,
  `f42b24b`, `79cd25a`, `2a4e636`), which are this copy's already; its uncommitted LINE_LEN_GLIDE and LINE_VELUM_GLIDE
  still not taken. Checked: of the 3890 knobs this copy holds, every one equals puhuja's `09815b1` but this copy's own
  (STRING_BULGE, STRING_BULGE_HZ). Motivation as above. Judged by: puhuja's search on speech (not an independent gate;
  09815b1's on the seed-2 nose, which this copy does not use; puhuja's last check, after 1000 knobs, still +205 words
  against the start, pairs -209.5). Here: the lead singer's and sing_line's tests pass; voice_oohs's onset check fails
  as before. The German line and the m/n/ng line sung, old against new: levels +0.04 and -0.03 dB. Listening:
  `listen/1210/knobs1045-{de,nasal}-{before,after}.wav`. Heard: "those are ok" (2026-12-10): kept.
- 92 more 2026-12-10, 94 values (the author: "copy knobs from ~/puhuja/"): the values of puhuja's `4e381dc` (knobs 1046-1083:
  38 moved) and `4f2aeab` (knobs 1084-1138: 54 moved; its check after 1100 knobs: dictionary +351, pairs -68, total
  +283 words against the start, after 1000 +205), both found on puhuja's seed-2 nose, which this copy does not use.
  Copied by name, in order: each changed value's old one checked equal to this copy's first (all 94; LINE_Z_FRIC and
  LINE_R_REL_AC stand twice, both places changed). Files: english.cc, puhuja.cc, string.cc, tuned_defaults.h.
  Nothing but knob values changed upstream in these commits. Checked: every knob this copy holds equals puhuja's
  `4f2aeab` but this copy's own (STRING_BULGE, STRING_BULGE_HZ). Motivation as above. Judged by: puhuja's search on
  speech (not an independent gate). Here: the lead singer's and sing_line's tests pass; voice_oohs's onset check
  fails as before. The German line and the m/n/ng line sung, old against new: levels +0.05 and +0.12 dB. Listening:
  `listen/1210/knobs1138-{de,nasal}-{before,after}.wav`. Heard: "sound is ok" (2026-12-10): kept.
- 21 more 2026-12-13, 22 values (the author: "copy the knobs into puhuja"): the values of puhuja's `4c8b0c8`
  (knobs 1139-1160: 21 moved; 1139-1149 by knob_force.py, 1150-1160 by the fast search, tools/knob_fast.py, Kennedy
  per sentence on 2 seeds), found on puhuja's seed-2 nose, which this copy does not use. Copied by name: each changed
  value's old one checked equal to this copy's first (all 22; LINE_POST_HW stands twice, both places changed). Files:
  english.cc, line.cc, puhuja.cc, tuned_defaults.h. Nothing but knob values changed upstream in that commit. Checked:
  every knob this copy holds equals puhuja's `4c8b0c8` but this copy's own (STRING_BULGE, STRING_BULGE_HZ). Motivation
  as above. Judged by: puhuja's search on speech (not an independent gate). Here: lead_singer, singer_styles,
  singers_together and voice_oohs pass. The German line and the m/n/ng line sung, old against new: levels +0.05 and
  +0.08 dB. Listening: `listen/1213/knobs1160-{de,nasal}-{before,after}.wav`. Heard: "it is good" (2026-12-13): kept.
- Both ways, 2026-12-12 and 13 (the author: "port copy changes back", then "let's now take a look at puhuja and
  pajupilli differences", "let's proceed"). To puhuja: this copy's singing interfaces, 2026-11-25 to 2026-12-12 (the
  plain closure to the chest apart), merged three ways on `6bbd096` into puhuja's `4f2aeab` (`e2bc7f8`) and into its
  main (`2cc3587`): every one off unless called, speech byte-identical there (English Kennedy whole and 7 bytes at a
  time, Finnish, it fr de es pt-br ru ja zh ar hi sw et, both voices, -duet, -g2p). From puhuja, here: `2cc3587`
  merged three ways on `e2bc7f8` with this copy's changes since (lastSubglottal; ring, nasal and grit): its knobs per
  voice (`VoiceKnob`, params.h: LINE_EH_W, LINE_TR_D_FRIC, LINE_TR_D_SLIT_X, STRING_BULGE_HZ and the others with an
  "@f" value, each voice's own), the nasal port's glide (LINE_VELUM_GLIDE 1, "sounds good") and the tract length's
  (LINE_LEN_GLIDE), the phrase-start pitch and the English reader's inline phonemes, and the 19 knobs the author heard
  on speech on 2026-12-12 ("they are all improvements"; "I like the piriform, comma is ok, down-new is ok"): ð
  (LINE_DH_SHAPE 1, LINE_DH_FRONT 0.5), ʊ (LINE_UH_*), k (LINE_K_X_FRONT, LINE_K_FINAL_SLIT_*,
  LINE_FINAL_K_PRESS_FLOOR, LINE_K_VOT_UNSTR_INIT), ɛ (LINE_EH_W 2, LINE_EH_N_OFF_MIX), LINE_EXPAND_PHYS_OFF_FRIC 0,
  MEL_CONT_M / _F 1.5, EN_DOWNSTEP 0.85. The frication noise is now upstream's, rng.h's draw as it is (this copy had
  it x 0.977, the old generator's spread: 0.2 dB more hiss now; the author upstream, 2026-12-11: "make noise generator
  in tract [-1, 1]"). Kept this copy's own: STRING_BULGE 0 and STRING_BULGE_HZ 600 for both voices (no @f), the nose
  on seed 0 unless a voice draws its own, the English phrase variation from rng.h (2026-12-02), and, new, LINE_PIRIFORM_HZ / _F 0: upstream's piriform notch (4300 / 4800
  Hz, on for speech since its 230d64d) took the singers' 2-3.5 kHz down 7.9 dB (Gute Nacht, the mix) and 11.1 dB (Abide
  with me, the quartet), their ring; without it every band of both pieces stays within 0.3 dB of before. Checked:
  every knob this copy holds equals puhuja's `2cc3587` but these. Here: the singer groups (lead_singer, sing_line,
  singer_styles, singer_chest, singers_together, voice_oohs, singer_turn, finnic_singing, iberian_lyrics) pass, 64
  checks, as before. Listening (30 s, the voice from 2 s): `listen/1213/sync-{gutenacht,hymn}-{old,sync,piriform}.wav`
  (old: before; sync: as taken; piriform: with upstream's notch). Heard 2026-12-13: "piriform feels a bit strange, it felt good on speech but here it is strange": the notch stays off in the copy. (Undone the same day: it was in the wrong place for a trained throat, now moved to the tube's top and on again: "2026-12-13: the piriform recesses beside the trained throat's tube".)
- Up to puhuja's main, 2026-12-13 (the author: "take the next steps"): `2cc3587..2cd03a7` merged three ways on
  `2cc3587` with this copy's changes since (the piriform at the trained tube's top, the Knob search session's 1139-1160
  and the bulge, above): knobs 1161-1200 (`6685e9b`) and 1201-1208 (`2cd03a7`); five computation fixes from upstream's
  physics review (`9895baf`: LINE_IFACE_HMEAN, STRING_REVFLOW, GESTURE_SNAP, LARYNX_CYCLE_INTERP, LUNG_DRAIN_MUL 2.4);
  the voice closer to the reference readings (`b8737a3`: STRING_SHEAR 6.508 -> 2, LINE_WALL_RADIATE 9.671 -> 3,
  LARYNX_SRC_SHELF2_DB 0 -> 6, the female tract shorter, LINE_TRACT_F 1.19, and her treble shelf gone, VOICE_TREBLE_F
  0; quieter pauses, lighter l and j, a shorter v, a brighter f); phrase dynamics (`ed77bbc`) and a phrase's start
  after a plosive clearing the last one's end voice (`a6e5075`). Conflicts: three, knob values only, upstream's taken
  (this copy's side held nothing of its own). Checked: every knob this copy holds equals puhuja's `2cd03a7`. Measured,
  the bands 80-300 / 300-1k / 1-2k / 2-3.5k / 3.5-5k / 5-8k / 8-16k Hz against before (dB): Gute Nacht's baritone
  alone -3.7 -1.4 +6.5 +8.9 +2.0 +2.9 +7.2; Abide with me -5.0 -2.9 +2.0 +4.2 +4.0 -1.9 -1.6. Nearly all of it is
  `b8737a3`'s (with its old values as parameters: within 1.1 dB, baritone, 1.2, hymn); the physics fixes, knobs and
  phrase changes together about 1 dB. Listening (30 s, the voice from 2 s): `listen/1213/import-{gutenacht,hymn}-
  {before,noref,after}.wav` (noref: all but `b8737a3`'s values). Heard: "after is more interesting, more powerful"
  (2026-12-13): taken whole. The singers' note, interval and intonation tables practised again on the new voice
  (`listen/1213/intone2`).
- Up to puhuja's main, 2026-12-17 (the author: "copy puhuja changes to pajupilli's copy of puhuja"): upstream's
  commits `2cd03a7..19e1e46` on the copy's files, replayed one by one as patches (the copy is not upstream's file plus
  its own changes everywhere: its langreader.cc and the IPA sounds of the newer languages in puhuja.cc predate
  upstream's rule languages, so a whole-file merge on `2cd03a7` was not possible). Taken: the planning / rendering
  contract comment at struct Event (`58127b5`); English line ends without meaning read as spaces (`25ab11d`,
  EN_UNWRAP 1); slightly breathy phrase ends (`911c139`); high vowels louder (`b9f0399`); phrase endings (`db2f6d7`);
  secondary stress shorter (`273c099`); function-word, phrase-first and schwa vowels shorter (`b44ace3`); shallower
  pitch dips between accents (`fd754ad`); sentence ends falling before the last vowel (`52bb867`); cavity knobs only
  for the phonemes with a shape (`433d352`); the typed param schema, the multi-constriction tract option and the
  clinical timing knobs, all off by default (`e301afb`); and the knob search's values 1209-1256 (`49d6b7c`, `c67db53`,
  `19e1e46`: 47 moved). Each owner-approved on speech by ear (the prosody commits) or chosen by the knob search. Not
  taken: `5e38ba7` (the removal of VQCS, the line's breath and squeeze, GAP_BREATH: off by default here and unused
  by the singers; four of its hunks did not apply, a half removal would be worse than none), `e816571` (four dead
  knobs' removal, three hunks did not apply), `73c5641` (this copy's own singing interfaces going upstream: already
  here); `d352fa4`, `4bb6536`, `150a358` were ported on 2026-12-16. Checked: every knob this copy shares with
  `19e1e46` has upstream's value; upstream's only are the newer languages' (AR_ ES_ ET_ HI_ JA_ LA_ PT_ RU_ SW_ ZH_
  ZU_, their IPA sounds' LINE_*), this copy's only are VQCS_*, GAP_BREATH*, LINE_BREATH*, LINE_SQUEEZE_*, DUR_CS_M_OTHER.
  Built (no warning in src/puhuja); the singer groups (lead_singer, sing_line, singer_styles, singer_chest,
  singers_together, voice_oohs, singer_turn, finnic_singing, iberian_lyrics): 63 of 64 checks pass, the one failure
  (singer_styles: src/singerstyle_data.h not what singer/styles/*.style give) the same without this sync. Motivation
  as before: the author wants upstream's speech model under the singers. Not yet measured in bands or heard on a
  song; the singers' practised tables were learned before it.
- Up to puhuja's main, 2026-12-18 (the author: "copy to pajupilli's puhuja", then "commit and push to github"):
  upstream's commits `19e1e46..107ce99` on the copy's files, replayed one by one as patches as on 2026-12-17. Taken:
  the physics upgrades behind `PHYS_UPGRADE` (`f4b942d`: the line's ALE pumping, wall and lip radiation, the folds'
  and strings' coupling; on by default as upstream), 16 numerical fixes (`17e36a5`), the vocal tract, lip, palate,
  teeth and fold acoustics (`a965c89`), `STRING_SHEAR` 2.0 -> 5.2 chosen by the owner's ear (`b49ebff`), and the knob
  search's values (`0303849`, `972f5ca`, `311b30c`, `107ce99`). Seven hunks did not apply and were ported by hand:
  `F0_DIP_AT_VL_CS` and `GAP_RE_E` in kEnd, `setHeadResonanceVoiceGate` in puhuja.h, setVoice's `womanBlend_` and
  the female f0 lines, the `STORY_GRAIN` block, `lc.womanBlend`, and larynx.cc's source shelves (the copy's VQCS
  corner kept; its low shelves now `memo(..., oneMinusExp)` as upstream's). Not taken: `a965c89`'s ʍ case (this copy's
  IPA table predates upstream's newer sounds). Built (no warning in src/puhuja). The singer groups: 60 of 64 pass;
  singer_styles fails as before; three new failures: lead_singer's soft note (velocity 30) 157 cents flat and
  10.4 dB down, singer_chest's chest level (-18.1 dB at the fundamental), both from `PHYS_UPGRADE` (they pass with
  `PUHUJA_PARAMS='PHYS_UPGRADE 0'`); and finnic_singing's Finlandia vibrato 13.8 -> 6.2 cents (asks > 12), which
  moves so on any perturbation (one knob by 1e-6 does it), not a specific change. The singers' practised tables and
  the 2026-12-18 `LARYNX_SQ_SHEAR` 0.45 were set with `STRING_SHEAR` 2.0. Not yet heard on a song.
- The singers' own glottal viscous drag (2026-12-19): `VocalFolds::Input::viscous`, `LarynxControl::viscousX`,
  `Synth::setGlottalViscosity` (folds.h, larynx.h, larynx.cc, puhuja.h, puhuja.cc), read in string.cc where
  `STRING_PHYS_FSI`'s Poiseuille drag is scaled (`poisScale * in.viscous`); 1 by default, so speech is as before.
  pajupilli's singers set 0 (`PJ_SINGER_GLOTTAL_VISCOUS`, src/jazzsinger.cc). Motivation: the author, on old against
  new physics in three songs: "the old physics sounds better right now, but let's go with the new physics and tune
  them to work better for us, for singing", "more like a musical instrument than a crow". Found by switching each
  of `PHYS_UPGRADE`'s 22 flags off singly: `STRING_PHYS_FSI=0` alone clears the failing singer checks and the
  roughness; within it `STRING_POISEUILLE=0` alone does (the separation ratio 1.4 and the contact toe 0.004 make it
  worse, `STRING_KV_SHEAR` 0.1 no better; a half and a quarter of the drag are as rough as all of it). Measured on
  the singer alone (pajupilli's tools/singertone.py; Gute Nacht's baritone and L'Heure exquise's contralto, 55
  vowels): old physics jitter 0.93 %, 6 vowels under 10 dB of harmonics to noise, 5 with a subharmonic; new physics
  3.54 %, 14, 4; new with the singers' drag at 0: 0.82 %, 3, 0. singer_chest passes with it; lead_singer's soft G4
  (+115 c, was -332 c) and finnic_singing's vibrato check still fail: the practised tables are from before the new
  folds. Not carried upstream.
- One more, 2026-12-18 evening (the author: "copy ~/puhuja's more recent changes into pajupilli, and the other way
  around if applicable"): upstream's `99c9751` ("Add anatomically missing vocal tract and sinonasal structures", on
  puhuja's local main, after `a965c89`), replayed as a patch on line.cc, line.h, puhuja.cc and puhuja.h: the
  laryngeal ventricle and false folds (`LINE_VENTRICLE`, the false folds' constriction by Expr::grit), the sphenoid
  and frontal sinuses (`LINE_SPHENOID`), the nasal valve (`LINE_NASAL_VALVE`), the nose's bony wall
  (`LINE_NASAL_WALL_RIGID`), the lateral pocket of l and the sublingual cavity of r (`LINE_LATERAL_POCKET`,
  `LINE_SUBLINGUAL`, Event::lineLateral / lineSublingual), the teeth's obstacle and the nose's turbulence
  (`LINE_TEETH_OBSTACLE`, `LINE_NASAL_NOISE`); all on with `PHYS_UPGRADE`, as upstream. Two hunks of puhuja.cc
  did not apply (the forwarding of an event after a plosive, where the copy also forwards `vqcs`) and were ported by
  hand; the lines changed are then upstream's count in each file (173, 16, 28, 2). Built, no warning in src/puhuja.
  The singer groups (lead_singer, sing_line, singer_styles, singer_chest, singers_together, voice_oohs, singer_turn,
  finnic_singing, iberian_lyrics): the three failures of the entry above remain (the lead singer's velocity 30 line
  -11.2 dB and its G4 -332 c, the baritone's chest -19.0 dB at the fundamental, Finlandia's vibrato 9.2 c), and they
  are that entry's, not this commit's: with the eight new knobs at 0 in the environment the same checks read
  -11.3 dB and -327 c, and -18.6 dB; with `PHYS_UPGRADE=0` lead_singer and singer_chest pass. Motivation as before:
  the author wants upstream's speech model under the singers. Not heard on a song. The other way: the copy's singing
  interfaces that upstream lacked (setFoldShear and LarynxControl::shearX, `LARYNX_SHEAR_MIN`, `LARYNX_SQ_SHEAR`
  0.45, setCycleVariation, setSungVowelEdges, Keyframe::sung with `SUNG_ONSET_FIX` and `SUNG_F0_MONOTONE`) were
  ported onto puhuja's branch `from-pajupilli-2026-12-18` (worktree /home/jyrki/puhuja-from-pajupilli, from
  `99c9751`), uncommitted there; speech with them is cmp-identical to `99c9751` on five English sentences (three in
  the male voice, two in the female) and one Italian.
- Brought up to date 2026-12-23 (the author: "integrate ~/puhuja changes"): upstream's main from `99c9751` to
  `1aabb01` (github.com/jyrkialakuijala/puhuja): LINE_ALE off by default (9a94e21, the buzz in the pauses), the
  knob search's 1270-1300 and STRING_CD 0.868 by ear (ab1a8a6, 8b86650, bfad8d4), piped prosody and pronunciation
  reading (03c625f), a smooth glottal opening, the stop's closed-channel flow and the tract's filtering scaled with
  the sample rate (4223921), stalled folds restarted after a pause (c7dd240), audible dental fricatives, vowel length
  by final voicing and every voice source at the string's level (024d47f, `carrierGain_`), the female voice's
  STRING_SHEAR 3.5 (a per-voice `VoiceKnob` now), taps, RED_FULL and the narrower F2/F3 of the male voice, the lip
  seal and the breathy phrase end's fade (ede19e3), and the clearer final t and k, the weak fricative fill and the
  hiss dip between sh and a dental (1aabb01). Files: english.cc, grid.cc, larynx.cc/.h, line.cc/.h, params.h,
  puhuja.cc/.h, string.cc, tuned_defaults.h, each merged three ways (base 99c9751, then ede19e3 for 1aabb01). Two
  conflicts, resolved by hand: in puhuja.cc the copy's sung vowel edges (setSungVowelEdges) and upstream's RED_FULL
  stand one after the other before the vowel's shape demand (one moves the edges, the other the shape); in string.cc
  upstream's per-voice STRING_SHEAR (the male 5.2 as before, the female 3.5). Not taken: main.cc (its default faint
  room, `-dry`), the Makefile, tests and tools. Built, no warning in src/puhuja. Singer groups (lead_singer,
  sing_line, singer_styles, singer_chest, singers_together, voice_oohs, singer_turn, finnic_singing, iberian_lyrics,
  choir, choir_pad): all pass but finnic_singing's Finlandia vibrato (5.7 cents, asks > 12), the fragile check
  noted above. Motivation as before: the author wants upstream's speech model under the singers. The singers'
  practised tables predate it; not heard on a song.
- Brought up to date 2026-12-23, evening (the author: "merge ~/puhuja improvements to pajupilli's version of puhuja"):
  upstream's main from `1aabb01` to `f330668`: the learned word melody (EN_MELODY 1, melody_model.inc) and word lengths
  (EN_TIMING 1, timing_model.inc) of read English, no d in nd before a consonant (EN_ND_ELIDE 2), lead, bass, minute,
  content and read by their context, a fill of the weak hiss of f, v and z with a ceiling (LINE_F_FILL 10, LINE_V_FILL
  100, LINE_Z_FILL 4, LINE_HISS_FILL_MAX 4000; VocalTractLine::setHissFill), the female source's shelf (LARYNX_SRC_SHELF_F_DB
  7.46 at 1875 Hz, kFemaleGain 3.2507 -> 2.9308) and RED_FULL@f 0.5 (050432a, b112ffc, f330668). Files: english.cc,
  larynx.cc, line.cc/.h, puhuja.cc/.h, tuned_defaults.h, each merged three ways (base 1aabb01), and the two new .inc
  files as they are upstream. One conflict, the include list of english.cc: both sides' kept. This copy's own:
  english.cc's gTraceTiming is thread_local (several singers read at once; upstream's plain static would be a data
  race). Not taken: the Makefile, tests and tools, and upstream's uncommitted LINE_VQF_*_LEN / _LLIP / _WC (all 0).
  Motivation as before: the author wants upstream's speech model under the singers.
  Judged by: one English line of 27 notes, before against after: the mezzo +5 dB at 2-4 kHz, +3 dB at 4-8 kHz, +1.3 dB
  in all; the baritone within 0.1 dB in every band. Singer groups (lead_singer, sing_line,
  singer_styles, singer_chest, singers_together, voice_oohs, singer_turn, finnic_singing, iberian_lyrics, choir,
  choir_pad): all pass but finnic_singing's Finlandia vibrato (6.2 cents, asks > 12), which failed before the merge as
  well (5.7 cents). The singers' practised tables (intonation, dynamics,
  evenness) predate it, the women's most of all. Not yet heard.
- Brought together 2026-12-24 (the author: "integrate ~/puhuja/ changes into pajupilli's copy", "bring your changes back to
  puhuja ... so that you don't need to always merge"): the files here are now puhuja's branch `from-pajupilli-2026-12-24`
  (`94177ed`: main `04a720b` and this copy's singing changes that were still missing there), byte for byte, but for two
  things kept on purpose:
  - line.h: noseSeed_ 0 (upstream 2). Every singer and caller here sets its own; the author merges the noses.
  - english.cc/.h: the phrase's draws from rng.h (phraseRng; upstream: a hash of the words, a change of its speech).
    Nothing in pajupilli reads sentences with it.
  From upstream: `04a720b` (LINE_VQF_{2,4,6,10}_LEN / _LLIP / _WC, all 0), the rule languages' readers and IPA sounds (new
  files language.h, lang_*.cc, zh_table.inc; langreader.cc/.h), a tap letting go at its own end, the line-wrap reading of
  curly quotes and bullets. Dropped here, as upstream dropped them (the author: rejected by ear; all were off): VQCS_*,
  LINE_BREATH*, LINE_H_BREATH, GAP_BREATH*, LINE_SQUEEZE_*, DUR_CS_M_OTHER. Changed on the way: the soft note's cycle mark
  (2026-12-22, below) acts only for a voice that called setPitchFlowMin, as every singer does: without that it changed
  speech; src/bandwords.cc now calls it (5, the default flow), so the band's calls stay as they were. Not taken:
  upstream's uncommitted work (-practice, a vowel's own tract length), main.cc, the fitting programs, tests and tools.
  Judged by: sample-identical before and after: a sung line in 16 languages (soprano; German and English also baritone)
  and the band's 14 calls by a man and a woman. Singer groups: all pass but finnic_singing's Finlandia vibrato, as before.
  To bring in a later puhuja: once that branch is in its main, copy its files over and keep the two differences above.
- Brought up to date 2026-12-24, later (the author: "bring ~/puhuja's changes into pajupilli/src/puhuja"): puhuja's main
  `be47967`, which has the singing branch of the entry above merged. New in it: a darker ʃ (LINE_POST_JET_D 0.092 -> 0.30;
  ʧ ʤ share the jet), t's own puff hold (LINE_T_VOT_HOLD_MS 65), the male's iː and æ (LINE_VQ_2_*, LINE_VQ_6_*, the new
  TractShape::dLen, a length change that lets go while the tongue tip makes a consonant), the female's iː uː æ ɛ
  (LINE_VQF_{2,4,6,10}_*), and setPractice (1 here: not used). Merged three ways (base 94177ed), no conflict; the two
  differences kept are as above (line.h's nose seed; english.cc/.h's phrase draws).
  Motivation as before: the author wants upstream's speech model under the singers.
  Judged by: 12 sung lines, before against after: the level within -0.8 .. +1.4 dB (the soprano most), 4-8 kHz -2.6 .. +5.4 dB,
  single 0.1 s frames -4.7 .. +6.8 dB; 11 of the band's 28 calls differ, -0.7 .. +1.5 dB, none in length. 25 singer
  groups: the same checks fail as before it and no others (finnic_singing's Finlandia vibrato; singer_ranges' countertenor
  and the baritone's passaggio at p; registers_yodel's two closed shares). The singers' practised tables predate it.
  Heard 2026-12-24, a soprano's English line before and after, matched in loudness (the author: "soprano vowels are better
  after"); the men's vowels not yet heard in song.
- Singing-only `LARYNX_SHEAR_MIN` floor (`0.62`, `src/puhuja/larynx.cc`, 2026-12-17): after upstream lowered
  `STRING_SHEAR` from `6.508` to `2.0` (`2.5` for singers via `PJ_SINGER_FOLD_SHEAR_X=1.25`), `LARYNX_SQ_SHEAR=0.35`
  multiplied forte-singing (`f`, `squeeze ~ 0.85..1.0`) shear down to `~0.88..1.02`, below `string.cc`'s `~1.0`
  oscillation threshold, causing silent fold collapses (`-40..-55 dB`) on baritone `A3..F4` at `f` and cracks on
  bass `D4` and baritone `Eb4`. Flooring `in.shear >= LARYNX_SHEAR_MIN` (`0.62` -> total shear `>= 1.24`) inside
  the singing-only `(thin != 0 || squeeze != 0)` path prevents forte fold collapse while leaving single-note `ff`
  (`sq ~ 0.60`, `in.shear ~ 0.66`) unclipped so `registers_yodel`'s `pp..ff` closed-quotient span stays intact;
  zero effect on speech.

## How it is built

Apart from pajupilli's own sources, into `build/libpuhuja.a` (the Makefile's `PUHUJA_FLAGS`:
puhuja's own flags, without `-ffast-math`, which its Makefile rules out: it lets glibc swap
exp/log/pow in vectorized loops). Everything is in `namespace puhuja`.

## Changes

### 2026-11-25: a pitch controller a singer can tighten
- Motivation: the lead singer (pajupilli's "Lead 6 (voice)") must land each note's pitch. Sung through the
  default voice (string folds, line tract), notes came out 25 to 240 cents flat and drifted inside the vowel.
  The folds' pitch controller learns only where the flow fluctuation exceeds kPitchLearnVib (98 cm^3/s); at
  sung pitches (110 to 260 Hz, male voice) the fluctuation measured 5 to 35, so the controller never engaged.
  The knobs are read once at static initialisation from the environment, so a host program cannot set them
  for one voice.
- Change: `LarynxControl` has `pitchControl` and `pitchLearnVib` (-1: the speaker's constants, as before);
  `FoldLarynx::step` (larynx.cc) uses them in the controller's relax, its learning gate and its gain.
  `Synth::setPitchControl(share, learnVib)` (puhuja.h) sets them; `Synth::tick` passes them on (puhuja.cc).
  Speech is unchanged: nothing calls the setter, and with -1 the code path computes the same values.
- Judged by: a measurement, not yet by ear. "dah doo dee", 500 ms a note, each key D2 to A4, male voice,
  share 0.6 and learnVib 3: the middle of every vowel within 13 cents of the key from D2 to C4 (it was 25 to
  240 cents flat on a test phrase). Above C4 the folds leave the pitch asked (D4 and up: 80 to 300 cents
  off, an octave low in places) and the level falls 10 to 15 dB; the female preset the same from E4. The
  first 150 ms of a note still scoop by 50 to 300 cents while the controller pulls in.
- For puhuja: a per-voice setting as here, or a singing mode that also sets the pitch anchors of a vowel
  (below). The range above C4 / D4 is the folds' own and needs work there, not in the controller.

### 2026-11-25: the tension a singer knows for a pitch
- Motivation: the author, on the singer's pitch: "probably a control system to maintain the pitch is needed --
  one control system with listening, like spectral matching, and another for knowing the approximate tension
  needed for the vocal cords". With the controller alone (the listening half), every note began 50 to 300
  cents off and was pulled in over its first 150 ms: the folds' tension for a pitch was learnt anew on each
  note, from the speaker's mapping (tension = pitch / kFoldNaturalF0).
- Change: `LarynxControl::tensionPrior` multiplies the folds' tension beside the controller's correction
  (larynx.cc, `FoldLarynx::step`). `Synth::setTensionMap(loHz, x)` gives it by pitch, a semitone an entry
  (puhuja.h; looked up in `Synth::tick`, puhuja.cc). `Synth::pitchCorrection()` (and
  `Larynx::pitchCorrection()`) reads the controller's correction, which is what a host learns the map from:
  it sings each pitch once and keeps the settled correction. Speech is unchanged: the map is empty, the prior 1.
- Judged by: see pajupilli's `src/jazzsinger.cc` (the practice at start-up) and its measurements; not yet by ear.
- For puhuja: the map belongs to the voice (learnt once per voice and fold model, stored with the preset),
  and should also depend on the vowel and the lung pressure, which move the pitch too.

### 2026-11-25: a low, still larynx
- Motivation: the author: "one needs to maintain the larynx in a relatively low position to have good voice
  -- if larynx is jumping up and down, it is difficult to sing in a controlled manner and voice quality will
  be bad". The line tract's larynx rises 1.5 to 2 mm in s, k, g and r (LINE_RAISE_*), right for speech.
- Change: `Synth::setLarynx(lowerCm, raiseScale)` (puhuja.h): the whole tract `lowerCm` longer, the consonants'
  rise x `raiseScale`, where the shape's length is set for the line (puhuja.cc, three places beside
  `lineExtra_`). Speech is unchanged (0 and 1).
- Judged by: not yet judged; pajupilli sings with 0.6 cm and 0 for now, values to be set by ear.
- For puhuja: a voice setting (a singer's posture), as here.

### 2026-11-25: a sung vowel holds its pitch from its beginning to its end
- Motivation: speech anchors a vowel's pitch at its centre (or, with a second pitch, at 0.25 and 0.9 of it:
  kFallAnchorAt, kFallEndAt) and glides between anchors through everything else. Sung with both pitches set to
  the note's, a 900 ms note still spent its first 225 ms gliding up from the last note: measured 120 to 190
  cents off over the first 100 ms of the long notes of a test line, with the tension map already in.
- Change: `Synth::Shape::sungAt` and `sungEndAt` (puhuja.h): with a second pitch set, the anchors' places as
  shares of the vowel, instead of the two constants (puhuja.cc, the vowel's pitch line in `emit`). Speech is
  unchanged (both -1). pajupilli sets them to 35 ms after the vowel's beginning and 35 ms before its end.
- Judged by: pajupilli's measurement of the same test line (src/jazzsinger.cc); not yet by ear.
- For puhuja: part of a sung-note call (pitch, length, the two anchors in ms), not fields of the speech shape.

### 2026-11-26: an expression line: breath pressure and vibrato over time
- Motivation: the author: "the director should be in charge of drama, vibrato and hairpins of the singer, too".
  pajupilli's director gives each note a level at its start and its end, a swell with its peak, and a vibrato
  (depth, rate, when it begins). Speech has one level a sound and no vibrato: a crescendo through a held vowel
  or a vibrato coming in late had no way in.
- Change: `Synth::setExpression(std::vector<Expr>)` (puhuja.h): points over the output's time (s), each a lung
  pressure factor and a vibrato (cents either way, Hz), straight lines between them. In the sample loop
  (puhuja.cc, beside the tension map): the pitch target x the vibrato before the pitch control and the tension
  map read it, the lung pressure x the factor after the line's level. Empty by default: speech is unchanged.
  The caller has to know when each sound falls in the output; pajupilli takes that from a first rendering's
  labels.
  Later the same day a fourth value a point, `cents`: the pitch target itself moved (default 0). The singer's
  practice needed it (the author: "practice the voice similarly to wind instruments, both for slurred and direct
  intervals"): one of the things tried on arriving at a note is aiming a little past it for some tens of ms, as a
  singer's folds are set for a leap; a vowel's two pitch anchors can only draw a straight line through the note.
- Judged by: pajupilli's measurement of a sung line (level and pitch tracks against the line asked); not by ear.
- For puhuja: part of a sung-note call, the contour given over the note's own length, so no first rendering is
  needed to place it.

### 2026-11-26: the mouth opened for high notes, and the folds brought together
- Motivation: a soprano sings above her vowels' first resonance, where the air column stops helping the folds
  (the author's notes on inertive reactance: she drops the jaw and flares the lips so that the first resonance
  stays at or just above her pitch, and all vowels move towards "ah" up there). pajupilli first tried this with
  `Shape::f1`: on the line tract the formant targets of a shape do nothing (the sound was the same bit for bit,
  as it was for `Shape::press`), the tube's shape comes from the phoneme. And the soprano's overtones are weak
  (on G5 the 2nd to 5th partials 27 to 45 dB under the fundamental): a way to bring the folds together was
  wanted to try a firmer closure.
- Change: `Synth::Expr::open` (puhuja.h; 0 by default): in the sample loop, where the line's shape for the
  moment is final (`lineShapePlanned`), the shape mixed 0.7 x open towards the table's "ah", the lip area
  x (1 + 1.5 open), the lip tube x (1 - 0.5 open), the oral area x (1 + 0.5 open).
  `Synth::setAdduction(rest)` / `LarynxControl::restX` (larynx.cc, after the voice-quality rest factors): the
  folds' rest gap and chink while voicing x rest. Speech is unchanged (0 and 1).
  And `Synth::Expr::neutral` (0 by default): the shape mixed towards the table's neutral vowel, at the same
  place as `open` (the author's notes on scat: at tempo the articulators cannot reach the vowels, which
  centralize to a schwa-like carrier between the consonants; and an unstressed syllable's vowel is reduced).
  Later the same day `Synth::Expr::adduct` (1 by default): the same factor over time, for stress in scat
  singing (the author's notes: a stressed syllable has the folds pressed together, a longer closed phase and a
  flatter spectral tilt, without more breath; a ghost note has them let apart, breathy).
- Judged by: see pajupilli's measurements of held soprano notes (src/jazzsinger.h); the closure moved the
  overtones by 1 to 3 dB at most and upset the pitch of single notes, and is not used.
- For puhuja: a jaw and lip gesture belongs in the articulation (a sung vowel's shape by its pitch), not laid
  over the finished shape; the folds' closure in the larynx control beside the glottal area.

### 2026-11-26: the vocal folds' mass by voice, and following the pitch
- Motivation: the string folds have one mass (0.15 g on 1.4 cm) and their stiffness grows as the square of the
  pitch asked. Sung, they held their pitch only to about D4; at a flute's pitches the voice gave almost no
  sound (the author: "it is producing no or almost no output in the flute range"). The author: "idealize the
  singer by changing the mass on the vocal cords to get higher -- if mass is changed, then it needs to be a
  controlled (PD-system) change that changes relatively quickly (like in ~3 ms to reach 98 % of the goal mass)
  since then the tension needs to be suitable fitted as well -- or otherwise, choose singers vocal coord mass
  initially based on their wished range". Both are in: a voice's own mass (a soprano's folds are shorter and
  thinner than a baritone's), and less of the fold swinging above the voice's passaggio.
- Change: `VocalFolds::Input::mass` (folds.h; 1 by default), used by the string folds alone (string.cc: every
  lane's mass and every stiffness derived from it x this, so the pitch is still the tension's);
  `LarynxControl::foldMass` (larynx.h), followed in `FoldLarynx::step` by a critically damped follower, 98 % of
  a change in 3 ms (larynx.cc); `Synth::setFoldMass(scale, kneeHz, power)` (puhuja.h): the mass x scale, and
  above kneeHz x (kneeHz / pitch)^power, set each sample from the pitch target (puhuja.cc). Speech is unchanged
  (1, 0: the mass table itself, bit for bit).
  Later the same day two more arguments, `knee2Hz` and `power2`: the author's table of the registers gives each
  voice a chest range, a crossover zone between two pivots (the primo and the secondo passaggio) and a head
  range, "a gradual overlap bounded by two pivot points", not one bend. The mass falls by one law through the
  zone and by another above it; the first pivot is rounded over a semitone either side. 0: one law, as before.
- Judged by: a sung scale C3 to E6 on "dah" (pajupilli, 2026-11-26). Mass 1: on pitch to D4, then 70 to 200
  cents off. Mass 0.5: to G#4. Mass 0.25: to C5. Mass 1 falling as (150 Hz / pitch)^1.5: within 7 cents from C3
  to E5 and from A#5 to D6, with a hole at F#5 and G#5 (240 and 95 cents flat; the pitch crossing the vowel's
  first formant, probably) and at E6. Lighter folds are far louder on the same breath (mass 0.5: +10 dB; the
  falling mass: +20 dB and more at the top); pajupilli levels that after the fact. Not judged by ear.
- For puhuja: the fold's length is a constant (1.4 cm), so a shorter fold is only stood in for by its mass; a
  voice preset would set length, mass and the chink together. The level should follow from the physics (a
  shorter fold passes less air), not be levelled afterwards.

### 2026-11-26: a voice between or beyond the male and the female preset
- Motivation: pajupilli's singers are nine voices, basso profondo to coloratura soprano. The author: "if it is a
  woman, the whole head is smaller, including nasal cavities, brains are 1.2 liters vs. man brain 1.4 liters, so
  probably in the same ratio other things, too", and: "the amount of female and male hormones can be a bit of a
  continuum so perhaps soprano could be slightly more feminine than the usual female head -- like the parameters
  could be 1.1 * female - 0.1 * male, for mezzo the defaults, and 0.9 * female + 0.1 * male for alto, and
  similarly for male voices". puhuja has the two presets and nothing between.
- Change: `Synth::setVoiceBlend(woman)` (puhuja.h, puhuja.cc): `setVoice` of the nearer preset (the pulse, the
  per-voice knobs and filters are one or the other), then every value of the `Voice` struct mixed
  male + woman x (female - male), and what `setVoice` derives from them set again. 0 and 1 return right after
  `setVoice`: the presets themselves, speech unchanged.
- Judged by: not judged; pajupilli uses -0.15 (basso profondo), -0.1 (bass), 0 (baritone), 0.1 (tenor,
  countertenor), 0.9 (contralto), 1 (mezzo), 1.1 (soprano), 1.15 (coloratura).
- For puhuja: the per-voice parameters chosen by `-female` at start-up ("@f" values) are not mixed and cannot be
  chosen in-process at all; a voice as a value from 0 to 1 would need them read per Synth.

### 2026-11-26: the folds shielded from the tract's sound pressure (a singer's setting)
- Motivation: the author on pajupilli's soprano: "soprano is still screatchy", "something strange is happening
  vocal folds ... feels like they need some stabilizing". Held notes showed the folds breaking into a rough swing
  about a semitone flat, the noise louder than the harmonics, wherever the sung pitch meets the vowel's first
  resonance: "ah" at G#5 and A5 (soprano), "ee" at E4, "oo" at F4; a longer tract moves the break down with the
  resonance. Fold mass (0.14 to 0.28), the mass law's pivots, the closure (x 0.7, x 1.3), the breath (x 0.7) and
  the mouth opening did not cure it; nor did the sample rate (48, 96 and 192 kHz sing alike). Speech never holds
  a pitch on a first resonance, so it does not meet this.
- Change: `VocalFolds::Input::shield, shieldHz` (folds.h), read in the string folds' step (string.cc) in place
  of STRING_P1SUP and STRING_P1SUP_HZ when shield >= 0; `LarynxControl::shield, shieldHz` (larynx.h, larynx.cc);
  `Synth::setTractShield(share, hz)` (puhuja.h, puhuja.cc). Default -1: the built constants, speech bit for bit
  as before. pajupilli's singers use 0.5 at 3000 Hz (PJ_SINGER_SHIELD, PJ_SINGER_SHIELD_HZ).
- Judged by: held notes, the pitch found and the harmonics' energy over the rest between 100 Hz and 12 kHz.
  Soprano "ah" G5, G#5, A5, A#5: 10, 8, -8, 14 dB and -112, -109 cents on the middle two, to 32, 18, 18, 21 dB and
  all within 3 cents. Her "ee" at E4: -143 cents and -0.5 dB to +16 cents and 10 dB. A baritone's notes move by
  a few dB either way, none breaks. Shares 0.5 and 1 at 300 and 1000 Hz did not cure all of it; 1 at 3000 Hz
  does but costs 3 to 5 dB of level in the fifth below the break. Not yet judged by ear.
- Later the same day, after the author's listening ("sounds much better, but still a little screechy ... perhaps
  go down to 25 %"): pajupilli's singers use 0.75 at 8000 Hz. Soprano, 27 held notes C4 to D6, notes with the
  harmonics under 15 dB over the rest: unshielded 3 ("ah"), 8 ("ee"), 8 ("oo"); 0.5 at 3000 Hz 0, 4, 7; 0.75 at
  8000 Hz 0, 0, 3 ("oo" at E5 to F#5, which only an opened mouth cures: fold mass, closure, damping, collision
  stiffness and the glottal inertance did not). No change in puhuja for this, only the values pajupilli passes.
- For puhuja: the note at STRING_P1SUP says a quick corner killed the male b d g voice bars; that was with the
  share 1 and other variants. The bars should be checked with 0.5 at 3000 Hz before speech takes this.

### 2026-11-26: the pitch line's own smoothness (a singer's held note)
- Motivation: the author heard the soprano as "still a little screechy". Her long notes in a song were steady
  in the folds but not in pitch: 20 to 30 cents of wander through a held note with no vibrato asked, from the
  motion plan's smoothness term (PLAN_EPS 0.05) rounding the pitch line as it does the formants. Speech wants
  that; a sung note is to hold still.
- Change: `Synth::setPitchSmoothing(eps)` (puhuja.h) and `planPitchEps_`, used in `planSentence` (puhuja.cc) for
  the pitch channel only when >= 0. Default -1: PLAN_EPS for all four channels, speech bit for bit as before.
  pajupilli's singers pass 0.001 (PJ_SINGER_PITCH_EPS).
- Judged by: E5, B5, E5 on "dah", 0.55 s each, the pitch every 40 ms: the middle of each note within 30 cents
  before, within 7 after. (The plan's pitch speed limit and its tolerance changed nothing there.)
- With it `Synth::setPitchDrift(x)` (puhuja.h; `pitchDriftX_` in the per-cycle drift, puhuja.cc): the speaker's slow
  random pitch drift (kPitchDrift, 1.2 %) x this, 1 by default (speech unchanged); pajupilli's singers pass 0.3
  (PJ_SINGER_DRIFT). In a song the middle half of the soprano's long notes wandered 8.3 cents with 1, 6.8 with
  0.5, 6.2 with 0.
- For puhuja: the plan also makes a pitch move three to four times as long as `Shape::sungAt` and `sungEndAt`
  ask (35 ms asked, 120 ms heard, the pitch keyframes being sparse); pajupilli now asks for 8 ms. A sung
  vowel's pitch anchors should be keyframes of their own.

### 2026-11-26: the tongue's body forward or back (a second-resonance control for singing)
- Motivation: the author: "this tuned resonance I like very much, let's build a second resonance for the octave
  partial -- build a control for a plausible second resonance". On the line tract `Shape::f2` has no effect, and
  the expression line could only open the mouth (the first resonance) or go to the neutral vowel. A soprano's
  partials 2 to 4 lay 19 dB under her fundamental in a song.
- Change: `Synth::Expr::front` (puhuja.h), followed like `open`; at `lineShapePlanned:` (puhuja.cc), after the
  neutral and open mixes: the pharynx's area x exp(k front) and the mouth cavity's / exp(k front) (k = ln 1.8,
  LINE_FRONT_LOG), the tongue constriction's place + 0.08 front of the length (LINE_FRONT_X), front limited to
  -1 .. 1. 0, the default: nothing, speech unchanged.
- Why this gesture: it is what a tongue does. Its body is one mass between the pharynx and the mouth: forward, it
  leaves room behind and takes it in front; the two cavities' areas change oppositely and the constriction goes
  with it. In a two-cavity tract that is the classical lever on the second resonance (the front cavity's), with
  the first moved less. No area is invented: the two cavities' product is kept.
- Judged by: held notes. A low voice on G2, the resonances read off the partials: "ee" second resonance about
  1800 Hz at -1, 2070 at -0.5, 2700 and up at +1 (the first 460 down to 200); "oo" 840 to 1400; "ah" only 1140
  to 1250 (its constriction is weak). Soprano, overtones 2 to 4 against the fundamental with front +1 against
  0: "ah" F#5 to D6 +6 to +14 dB; "oo" G#4 to D6 +5 to +21; "ee" G#5 to C6 +2 to +5. With -1 her low "ee" and
  "oo" (C4 to F#4) gain 15 to 22 dB, mostly by the first resonance rising (the vowel darker). Not judged by ear.
- For puhuja: a real tongue model (the body's place and height as two numbers, the areas following) would give
  this and `open` from one mechanism; the resonances should be computed from the area function so that a
  singer can ask for "the second resonance at 2 f0" and not for a tongue position found by trial.

### 2026-11-26: the tract shield, for puhuja to explore in speech
The author asked for the shield to be described for puhuja and for its physical plausibility. This is that note;
no code beyond the entry "the folds shielded from the tract's sound pressure" above.

What the model does. A layer of the string folds is pushed sideways by the pressure on its medial surface times
that surface (STRING_KAPPA). Upstream of the narrowest point that pressure is the subglottal one; downstream of
it, and on the upper layer when the folds are shut, it is p1, the sound pressure in the tract's first section,
taken whole (string.cc, `p = j < jClosed ? in.ps : in.p1`). Nothing presses back. The shield takes
`share x lowpass(p1, hz)` off every layer's pressure. The flow equation is not touched: the air through the
glottis is still driven by `ps - p1` in full.

What it cures. Where the pitch meets the tract's first resonance, p1 at the pitch's own frequency is large and
turns from in step with the flow to against it within a semitone or two. Acting whole on the tissue it throws
the folds into an uneven swing about a semitone flat. Held soprano notes with the harmonics under 15 dB over
the rest, of 27 from C4 to D6 on "ah", "ee", "oo": unshielded 3, 8, 8; share 0.5 at 3 kHz 0, 4, 7; 0.75 at
8 kHz 0, 0, 3; 1 at 8 kHz 3, 3, 5 (too much is worse again). In a song: worst tenth of notes 66 cents off
unshielded, 20 with 0.5 or 0.75.

Why it may be physical, and where it is not.
- A fold is not a wall with air on one side. Above and beside its upper part lies the laryngeal ventricle, an
  air space open to the tract just above the folds. Being small it follows the tract's pressure there up to a
  few kHz. So the same p1 that pushes the fold's upper medial surface outward also presses on its upper and
  outer surface from the ventricle, inward and down. Sideways, the two largely cancel: a fold immersed in p1
  feels the pressure drop across the glottis and little of p1 itself. This is the argument of the existing
  STRING_P1SUP note, there applied only to the slow part (10 Hz, the mouth pressurised in b d g); the ventricle
  does not stop following at 10 Hz, so the argument holds for the sound as well.
- The cancelling cannot be whole. The surfaces differ in size and direction, the ventricle's opening has its own
  inertance, and the lower (body) layer is not reached from above at all. A share between a half and nine
  tenths is what the geometry allows; 0.75 is fitted by ear and by the counts above, not derived.
- Downstream of where the jet leaves the wall the pressure on the medial surface is near p1, but upstream of
  that point it is set by the flow (Bernoulli) and not by p1. The model gives p1 to the whole downstream part;
  that overstates p1's hold on the tissue, in the same direction as the shield corrects.
- The flow's coupling to the tract is kept on purpose. The tract's inertance skewing the flow pulse is what
  gives a voice its power and is well measured; only the tissue's direct push from p1 is reduced. Real voices
  do break where pitch crosses the first resonance (untrained singers, children); trained ones avoid it by
  moving the resonance. So some of the unshielded behaviour is real, and its size here was not.
- Not physical as built: the share is taken off all layers, also the upstream ones that never see p1 (for them
  it is a small wrong force, s x p1 against ps); and the corner frequency stands for the ventricle's own
  resonance without modelling it.

What to try in speech.
1. Shares 0.25, 0.5, 0.75 with the corner at 1, 3 and 8 kHz, against the male b d g voice bars (they died with
   share 1 and a fast fall), the voiceless fricatives' hiss (0.8 dB weaker with the slow share 1) and the
   aspiration after t and s.
2. The female voice on close vowels at accent peaks: her pitch (250 to 350 Hz) meets the first resonance of
   "ee" and "oo" there, the case this cures in singing. Look for rough or flat "ee"/"oo" under accents.
3. The more physical form: take the share off the downstream surfaces only, and give the ventricle its own
   small volume and neck (a Helmholtz side branch at the tract's first section) so that the corner and the
   share follow from two lengths and an area instead of two knobs.
4. Keep the slow share (STRING_P1SUP, 10 Hz) apart from the fast one: they answer different questions (a
   pressurised mouth, a resonance at the pitch) and may want different values.

### 2026-11-27: period doubling throughout (a singer's subharmonic)
- Motivation: the author asked for a faint subharmonic under the soprano ("perhaps a -20 db subharmonic on
  soprano voice would make it more realistic"; after hearing it: "remove the subharmonic or put it at -45 db").
  Speech has period doubling only in a creaky phrase end (CREAK_END_DIPLO).
- Change: `Synth::setDiplo(float x)` (puhuja.h; `diploX_`), which in puhuja.cc sets `lc.diplo` to at least x on
  every sample: alternate glottal cycles' breath pressure +-x and tension +- CREAK_DIPLO_Q x (larynx.cc,
  unchanged). Default 0: speech is unchanged.
- Judged by: the partial at half the pitch against the fundamental on the long notes of a song, soprano:
  -38 dB at 0.03, -32 at 0.06, -26 at 0.12, -21 at 0.24 (6 dB a doubling), a partial at 1.5 times the pitch as
  strong. The pitch falls by the square of x (7 cents at 0.12, 30 at 0.24), which the singer aims above. The
  singer uses 0.0135 (about -45 dB) for the soprano, none for the other voices.
- For puhuja: as it is (a call), or a knob beside CREAK_END_DIPLO; the pitch fall wants a look if it is used
  strongly (the tension share, CREAK_DIPLO_Q, is the likely cause; not tested).

### 2026-11-27: the jaw dropped with the mouth's corners in (a singer's tall mouth)
- Motivation: the author, on the soprano: "the soprano could open mouth more in the high notes, and keep mouth
  sides narrow, so that the backwave goes from the teeth back to the throat, and the sound would be a bit more
  'open' and less stressed". `Expr::open` is the other gesture: towards "ah" with the lips flared and their
  tube shortened.
- Change: `Expr::tall` (puhuja.h, 0 .. 1, the last field, default 0; `exprTall_`). In puhuja.cc the vowel's
  shape keeps its place and the mouth's cavity grows x LINE_TALL_ORAL (1.6), the lips' opening
  x LINE_TALL_LIP (1.25), the lip tube x LINE_TALL_LEN (1.15); and `open`'s lip flare is taken back with it (the
  opening's growth to 0.4 of it, the tube not shortened). Speech sets no expression: unchanged.
- Judged by: a song, soprano, 168 vowels, tall from A4 to A5: the pitch miss the same (median 3.4 -> 3.5
  cents), the harmonic share the same (20.5 -> 20.9 dB), the fundamental stronger against the overtones
  (overtones 2 to 4: -8.2 -> -9.6 dB; partial 3 -4.1 -> -6.7 dB), 2.5 to 6 kHz 0.5 dB less. Not yet heard by the
  author.
- For puhuja: no use in speech as it is.

### 2026-11-28: one random number generator, xoshiro256** (rng.h)
- Motivation: the owner's rule, "never cook your own random numbers" (2026-11-28): every random or noise source
  in pajupilli, this copy included, draws from one well-tested generator, not from hand-made multiply-and-shift
  steps or hashes.
- Change: `rng.h` (new): `puhuja::Rng`, the same generator as pajupilli's `src/rng.h` (xoshiro256**, seeded
  through splitmix64; `next`, `uniform`, `unit`, `sym`, `pair`, `randomSeed`), its own copy so that puhuja
  builds without pajupilli's headers. `filters.h`: `nextNoise` takes an `Rng&` and returns its `uniform()`
  (was a multiply-xorshift step on a `uint64_t`). `puhuja.h`: `Synth::rng_` an `Rng` (the same start value as
  its seed); `larynx.h/.cc`: the larynx models' `init` and their shared `rng_` take an `Rng*`. `puhuja.cc`: the
  hand-written splitmix64 finaliser gone; `seedNoise` and the per-input-line reseed mix the seed, the line's key
  and the line tract's tag ("line") through `Rng`'s own seeding. `grid.cc`: the grid larynx's fixed mass
  inhomogeneity drawn per mass from an `Rng` seeded by (fold, layer, column), not a multiplicative hash.
  `line.h/.cc`: LINE_NOISE_RNG 1 draws from an `Rng` member (`fixedRng_`, reseeded with the line's noise).
  Not changed: the line tract's default frication noise (LINE_NOISE_RNG 0, the "first form" in line.cc), still
  its own generator: its [-2, 0) output is what the tuned defaults were measured with; to be replaced when it can
  be judged.
- Default behaviour for speech: every noise draw differs (other streams of the same distributions: uniform in
  [-1, 1) as before), the folds' jitter, shimmer and micro-variation, the formant path's noise and the grid
  larynx's mass pattern included; with PUHUJA_SEED the seeds give other draws than before.
- Judged by: compiles; the distributions are the same, the draws other ones. Not yet measured or heard.
- For puhuja: as it is.

### 2026-11-29: the collision's thickening (a prototype, off)
- Motivation: the author, on the singers' rasp: "when the voice cords hit together, perhaps they could move the
  energy to thickening and then this thickening could release energy for getting out of the closed situation".
  The collision was a linear spring with almost no loss of its own; more loss (STRING_ZCLOSED 0.3, 1.0) made the
  cycles less regular, less (0 .. 0.095) changed nothing beyond two renders' spread.
- Change: string.cc / string.h. Each lane of each layer has a thickening coordinate q (the lane's mass, a spring
  to STRING_BULGE_HZ, damping ratio STRING_BULGE_ZETA); the contact spring feels the squeeze less STRING_BULGE q
  and pushes q with STRING_BULGE times its force. STRING_BULGE 0 (the default): the code is not run, speech and
  singing as before.
- Judged by: measurement only, one song, unpractised, no vibrato (the vowels' sounding parts; two renders of the
  same setting differ by 0.5 dB of cleanliness). Tenor, 1 / 600 Hz / 0.2: cleanliness 16 -> 18.7 dB, its worst
  tenth 9 -> 10.7 dB, the pitch miss's worst tenth 40 -> 34 c, 2.5-5 kHz -3.3 dB, the first 60 ms a little less
  regular. Baritone: no change. Soprano: much worse (21 -> 14 dB) with the thickening's resonance in her sung
  range; 1200 Hz costs her 1.4 dB. 300 Hz spoils the tenor too. So the resonance has to stay above the sung
  pitch; a fixed frequency cannot serve every voice. Not heard by the author.
- Then (the author, of the tenor's render with 1 / 600 Hz / 0.2: "I like"): a voice's own setting,
  Synth::setFoldBulge(share, hz, zeta) through LarynxControl and VocalFolds::Input (puhuja.h/.cc, larynx.h/.cc,
  folds.h, string.cc); share < 0, the default, leaves the knobs' (off). pajupilli gives it to the tenor only.
- For puhuja: a knob and an API call as they are; whether speech gains is not known.

### 2026-11-29: the plain closure
- Motivation: the author, after the thickening: it "would allow to adjust heuristics related to the waveform
  shape that have been built into the vocal cord dynamics", "or remove or simplify some of those heuristics".
  Four helpers at the closure were fitted on speech: the extra damping while touching (STRING_ZCLOSED), the
  closed lanes sharing their layer's velocity (STRING_CSMOOTHMS), the rounding of the heard area (STRING_ROUND)
  and the smoothing of the forces along the cord (STRING_FSMOOTH).
- Change: Synth::setPlainClosure(bool) through LarynxControl::plainClosure and VocalFolds::Input::plain
  (puhuja.h/.cc, larynx.h/.cc, folds.h, string.cc): on, the four are left out in StringFolds::step. Off, the
  default: as before, for speech. pajupilli sets it for every singer.
- Judged by: one song, unpractised, no vibrato, each voice against itself (the four knobs at 0). Cycle to cycle
  change of the period: soprano 1.14 -> 0.98 %, mezzo 1.88 -> 1.68, contralto 2.16 -> 1.94, tenor (with the
  thickening) 2.43 -> 2.17, baritone 3.50 -> 3.08, bass 3.56 -> 3.22, profondo 4.04 -> 3.57. Cleanliness:
  soprano +1.0 dB, mezzo +0.6, contralto -0.2, tenor +0.4, baritone -1.2, bass -0.6, profondo -1.1; the three
  low men's pitch misses larger (worst tenth 32-35 -> 40 c) and 4-6 dB more between the partials. 3 dB or more
  brighter above 2.5 kHz (the tenor gets back what the thickening took). The author heard the low men's:
  "I like bass-relax and profondo-relax, and baritone also ok". The women's and the tenor's go by the numbers.
- For puhuja: the API call as it is; for speech each of the four is still a knob to search over.

### 2026-12-02: the line tract's noise and the phrase variation from rng.h
- Motivation: the owner's rule, "never cook your own random numbers", and pajupilli's survey of weaknesses
  (weaknesses.md 2.8): the line tract's frication noise was still its own generator (left so on 2026-11-28,
  above, until it could be judged), its output in [-2, 0) (mean -1.12: a standing offset, a thump on each
  fricative on a path that is not high-passed); and the reader's phrase-to-phrase variation (pitch and pause)
  came from an FNV-1a hash of the phrase's words, a multiplicative hash as a random source.
- Change: `line.cc`: `VocalTractLine::noise` draws `nextNoise(fixedRng_)` (rng.h), uniform in [-1, 1), times
  0.977, so its spread is the first generator's (std 0.564 against 0.577: measured over 200 000 draws of the old
  sequence; lag-one correlation -0.004, white as the new one), without its offset; the old generator (`sar`,
  `rotOld`, `rng_`) and the knob LINE_NOISE_RNG are gone (`line.h`: `reseed` reseeds `fixedRng_` alone).
  `english.cc/.h`: `phraseRng` seeds an `Rng` with `std::hash` of the phrase's words (each followed by a space);
  `phraseHash` (the pauses' variation) is its first `sym()`. The phrase's pitch: its start's variation is the
  first draw, the level ending (one in kLevelEndingEvery) and the ending's depth (-1, 0, +1 x kEndingVariety)
  from the second (`next()`; they were the hash modulo and its bits from 10 up). The same text still gives the
  same draws. Speech: every hiss is another draw of the same level, its mean now zero; each phrase's variation,
  level ending and ending depth other draws of the same distributions.
- Judged by: the level match above; built, the singer renders. Not yet heard.
- For puhuja: as it is.

### 2026-12-07: the pitch controller times cycles at small flows
- Motivation: pajupilli's lead singer now sings a pianissimo on a fifth of the usual breath pressure (its
  practised dynamics). There the mean glottal flow is under the 5 cm^3/s from which the pitch controller times
  the voice's cycles, so nothing was measured or corrected: the baritone's A3 71 to 85 cents flat from pp down,
  the mezzo's A4 26 to 72. Speech does not go that soft.
- Change: `larynx.h`: `LarynxControl::pitchFlowMin` (< 0: 5, as before); `larynx.cc`: the cycle mark's condition
  uses it; `puhuja.h/.cc`: `Synth::setPitchFlowMin(float)`, passed on with the pitch control. Speech unchanged
  (never set). The singer sets 0.5 (PJ_SINGER_EAR_FLOW) and its learning threshold 0.5 (PJ_SINGER_EAR_VIB, was
  3: a soft note's flow swings 1.4 to 2.3).
- Judged by: the ladder pppp .. ffff on one note, mezzo and baritone: every mark within 1 cent. Heard in a song
  with the rest of the day's singer work: "approved!" (2026-12-07).
- For puhuja: as it is (an API call; the default the speaker's).

### 2026-12-07: each voice its own nose
- Motivation: the nose's tree of cells (LINE_NTREE, taken today) draws its cells' unevenness from rng.h on a fixed
  seed per side, at the line's building, so every voice has the same nose: a lead singer and the harmony singer under
  it, or two players calling at once, were one nose twice. This project gives no two voices one stream.
- Change: `line.h/.cc`: `VocalTractLine::setNoseSeed(uint64_t)`, `noseSeed_`: 0 keeps the fixed seeds (upstream's
  nose); else one generator on the seed draws both sides in turn, now if the line is built, else when it is (never
  with the frication noise's reseeds, which come while it sounds). `puhuja.h`: `Synth::seedNose(uint64_t)`. Speech
  unchanged (never set). pajupilli: the singer seeds it by `streamSeed(Stream::kSingerNose, singer)`, the band's
  calls by `streamSeed(Stream::kCallNose, speaker)` (one speaker's calls the same nose, as one person's).
- Judged by: the lead singer's tests pass; a bluegrass piece's calls (2 in words, the "hey", the whoop and
  yee-haw) render finite. Heard only with the nose sync above (in its "after", kept 2026-12-07).
- For puhuja: a seed for the anatomy beside PUHUJA_SEED (a speaker's nose), if it wants speakers of its own.

### 2026-12-07: a tilt on the folds' flow for the singer's colour by level
- Motivation: pajupilli's lead singer's practice found the voice's colour hardly follows its level: over 40 dB of
  level the sound over 1 kHz against under it moves 1 to 6 dB, where a voice brightens faster than it grows. The
  controls at hand did not move it: Expr::adduct 0.6 .. 1.6 under 1 dB of level and no colour (the rest gap matters
  only at the softest breath); LARYNX_SRC_SHELF_DB acts on the male voice alone and raises its level more than
  its colour.
- Change: `larynx.h`: `LarynxControl::tiltDb`, `tiltHz` (0 dB, 1200 Hz); `larynx.cc`: a first-order shelf on the
  flow as the line tract receives it, after the source shelves (y + (G - 1)(y - lp(y)): unity below the corner, no
  DC change; the low-pass runs at 0 dB too). `puhuja.h/.cc`: `Expr::tilt` (dB, interpolated like the others),
  `Synth::setTiltHz`. Speech unchanged (no expression line: 0 dB).
- Judged by: the ladder pppp .. ffff with 0.4 dB of tilt per dB of level: the 2-4 kHz band against under 1 kHz
  spans 14.6 dB on the mezzo's A4 (7.0 without), 12.7 on the baritone's A3 (8.5); pitch within 1 cent. Not yet heard.
- For puhuja: a stand-in for the folds' closing speed growing with the pressure, which the fold model should give
  by itself; as it is until then.

### 2026-12-07: the tract shield by the moment (Expr::shield)
- Motivation: pajupilli's mezzo sang her top flat: A5 on "ah" 109 cents (G#5 30), "ee" 82 to 160 cents from F#5
  up, at every breath pressure, the pitch controller at its limit. The tract shield (2026-11-26) cures it (0.75:
  within 5 cents) but changes the voice below (F5 6.7 dB softer), so it must come in at the top only.
- Change: `puhuja.h`: `Expr::shield` (-1: none); `puhuja.cc`: interpolated, and the larynx gets the larger of it
  and setTractShield's. Speech unchanged (no expression line).
- Judged by: the mezzo's keys 76 .. 81 probed at three pressures. Not yet heard.
- For puhuja: as it is.

### 2026-12-07: the sounds of IPA for a singer (Synth::ipaSounds, langSounds, languageSetup)
- Motivation: pajupilli's singer sings German and Italian words with its own timing, level and pitch: it pushes
  phoneme by phoneme with a Shape of its own, not text. It needs a word's sounds as the readers make them, with
  each sound's articulation (ç is ʃ at the palate in i's shape, ɲ n under j's tongue, the trilled r ...), which
  pushCodepoint builds into the Shape and push merges (a tie bar's affricate, a long consonant, a mark on the sound
  before).
- Change: `puhuja.h/.cc`: `Synth::Sound` (phoneme, Shape, long, stress, word start) and `Synth::ipaSounds(ipa)`:
  pushText's reading with `emit` recording the tokens instead of sounding them (`capture_`; prosodyOverride left
  out), the reading state set aside and put back. `Shape::nonSyllabic`, set by the non-syllabic mark (ɪ̯ ʊ̯ ɐ̯): the
  vowel is the glide of the syllable before (the sound unchanged). `langreader.h/.cc`: `languageSetup(lang, synth)`
  (the language's settings on a synth, as LangReader's constructor puts them) and `langSounds(lang, word)` (the
  word's IPA by LangReader::ipaOf, its sounds by ipaSounds, in a synth of the language's settings kept per thread).
  Speech unchanged (none of them called by the readers).
- Judged by: German and Italian lyric lines dealt (PJ_LYRICS_TRACE in pajupilli): ç, x, the diphthongs' glides, the
  trilled r, ʎ, ɲ, the double consonants and the stress where the reader puts them.
- For puhuja: as it is (an API for a host that times its own sounds).

### 2026-12-07: the lungs' air read from outside (Synth::lungVolume)
- Motivation: pajupilli's singer is to plan its breaths by the air its phrases take (SingerDesign.md 4.3, 6.6);
  the air in the lungs as rendered could not be read.
- Change: `puhuja.h`: `lungVolume()` returns `lungVolume_`. No change to the sound.
- Judged by: the singer's air log.
- For puhuja: as it is.

### 2026-12-07: the uvular r's place a parameter (LINE_UVULAR_X); a burst before a nasal, open
- Motivation: pajupilli's singer on Après un rêve, "pour m'enfuir" (the owner at 1:06: "some unfortunate event ...
  probably an Inf or a very large value"): the uvular ʁ (ʒ made at 0.54 of the tract) followed by m or n, also
  across a 50 ms silence, made the voice's output burst to 4000 times its usual size for some 30 ms. By the
  place: 0.46 worse (40000 times), 0.50 .. 0.56 as bad, 0.58 40 times, 0.60 none: the narrowing behind the
  velum's port (0.55) as the port opens.
- Change: `puhuja.cc`: `kUvularX` is `param("LINE_UVULAR_X", 0.54)` (was a constant), for the search. The default
  and the sound unchanged. The singer goes round it (src/jazzsinger.cc, PJ_SINGER_UVULAR_NASAL_X: such an r at
  0.60); the cause in the tract (line.cc: the port's tap, the narrowing's noise or sink upstream of it) is open.
- Judged by: the raw voice's largest sample against its mean size per phrase (PJ_SINGER_BURST_LOG): 3855 -> 9.
- For puhuja: the burst is likely there too for ʁ + nasal; to be looked at.

### 2026-12-07: the folds' tension known beforehand along the expression line (Expr::prior)
- Motivation: pajupilli's lead singer is to have its intonation practised (the owner: "having an intonation table
  for all pressures, could help to get it approximately correct without having to go too deep and then recover
  etc. Practicing with the intonation hearing control off could build a 'muscle memory' for this"). With the
  pitch controller off a held note came out 100 to 270 cents off either way by key, vowel and lung pressure. The
  tension map (setTensionMap) goes by pitch alone and is set once; `Expr::cents` moves the pitch meant, which the
  controller then steers to, so neither can carry a correction by the pressure of the moment.
- Change: `puhuja.h/.cc`: `Synth::Expr::prior` (cents, 0 by default, the struct's last member), read along the
  line as the other members (`exprPrior_`) and multiplied into `LarynxControl::tensionPrior` after the tension
  map's. The pitch meant and the controller's target are not moved. Speech and every line with prior 0 unchanged.
- Judged by: pajupilli's `-singer-intonation` practice (the ear off, the miss of each held note before and after)
  and the singer's tests.
- For puhuja: as it is (an API for a host that knows its voice's tension by more than the pitch).

### 2026-12-08: the first breath in, given (Synth::setFirstBreath)
- Motivation: pajupilli's singer sings each phrase on a new Synth, so every breath in was the speaker's first: the
  same 0.47 s from rest to full, before a two-note phrase as before a twelve-second one. The singer plans its
  breaths by the air the phrase to come needs (SingerDesign.md 4.3, 6.6) and must say how long and how deep.
- Change: `puhuja.h/.cc`: `setFirstBreath(ms, cm3)`: the first breathPoint takes `ms` in place of its own length,
  and the lungs begin `cm3` under full (so the inhale's rate, and with it its noise, is the air over the time).
  Not called: as before. Speech unchanged.
- Judged by: the singer's breath lengths in its trace; listening pairs.
- For puhuja: as it is.

### 2026-12-08: sung, a vowel before a nasal keeps the velum shut to the last
- Motivation: the line tract opens the velum part way through a vowel before m, n, ŋ for a share of the vowel's
  length (speech's nasalization, English's). A sung vowel is held: "lu-" of "lumière" fell 9 dB through its half
  second, a vowel held 1.6 s before an m was nasal for most of a second; and the sung languages (French above all,
  where a nasal vowel is another word) keep the vowel oral.
- Change: `Synth::setSungNasalLead(ms)` (puhuja.h, `sungNasalLeadMs_`); in puhuja.cc's event planning, when set, a
  vowel before a nasal consonant keeps the port shut and opens it to LINE_ANTICIP_NASAL's share over the last `ms`
  only; a nasal vowel (Shape::nasal) keeps its own port. Not called: as before. Speech unchanged.
- Judged by: the raw voice's level through "vers la lu-miè-re" (the u steady before the m); listening pairs.
- For puhuja: as it is (a singing mode's call).

### 2026-12-08: a pause shorter than its own wait no longer stops the breath for good
- Motivation: a pause's event waits 40 ms after a final voiceless fricative (60 after a plosive) and then stops the
  breath over 80 ms. Speech's pauses are longer; a singer's articulation rest of 45 ms inside a phrase is not, and
  the event came after the next sound's own beginning (its lead into the pause): the breath stayed at nothing until
  some later sound asked for it. Après un rêve's "in-con-" (after the devoiced r of "splendeurs") was a second of
  silence, "l'au-" a quarter (the owner, 2026-12-08: "in 'inconnues' the female singer has a hickup").
- Change: puhuja.cc emit(): the waiting event's time is kept (`pauseCutT_`, `pauseCutT0_`, puhuja.h); when the next
  sound that is not a pause is emitted and the event is due later than 45 ms before it, the event is moved to there
  (not before the pause's beginning). A pause longer than the wait plus 45 ms: unchanged, so speech is.
- Judged by: the raw voice's level through the phrase with the singer's rests under 60 ms made again
  (PJ_SINGER_REST_LEAST_MS=20): no silent syllable.
- For puhuja: as it is.

### 2026-12-08: the sounds of Spanish and Portuguese for the IPA reader (Synth::setIpaIberian)
- Motivation: pajupilli's singer sings Spanish and Portuguese words (the owner, 2026-12-08: "sing in Spanish and
  Portuguese"), read by rule in src/lyrics_iberian.cc into IPA and given their articulation by `Synth::ipaSounds`.
  Four of their frequent sounds the reader did not have: β (Spanish b, v between vowels) was not read at all, ʝ
  (Spanish y, ll) neither, ɾ (the single r of both languages) was the untrilled r of the table, as long as any r,
  and ɨ (European Portuguese's unstressed e) was read as i.
- Change: `puhuja.h`: `Synth::setIpaIberian(bool)` (`ipaIberian_`, off by default). `puhuja.cc`
  `pushCodepoint`, when it is on: β is the approximant ʋ made at the lips (`LINE_BETA_X` 0.97); ʝ is ç's voiced
  partner, ʒ at the hard palate in i's shape at 0.6 of its level (`LINE_PALATAL_VOICED_LEVEL`); ɾ is the trilled
  r held for one contact of the tongue tip only (`Shape::trill` 1 with `Shape::ms`, `LINE_TAP_MS` 44: the trill's
  first contact, a quarter cycle in at 26 a second, is over by 37 ms); ɨ is i's tongue half way to the neutral
  vowel's (`LINE_BARRED_I_MIX` 0.5). Speech and the other languages' readers: unchanged (none of them sets it;
  the symbols read as before).
- Judged by: the singer's raw sounds on a Spanish line (PJ_SINGER_RAW_AT): the ɾ of "Morena" 44 ms long with
  one dip of the level (15 dB under the vowels for some 40 ms), the rr of "Sierra" (pajupilli gives the trilled
  r 80 ms) two dips. β, ʝ and ɨ not yet heard by the owner, and not measured against speakers.
- For puhuja: these would be plain rows of the IPA reader for a Spanish and a Portuguese LangReader (with the
  lexicon tables the other languages have); the tap's length belongs with the trill's knobs.

### 2026-12-08: the trained singer's throat (Synth::setSingTract, VocalTractLine::setPiriform)
- Motivation: the owner, 2026-12-08: "perhaps there are more possibilities for 'head resonances' than the nasal
  resonances, since the singing sounds still like it is throaty and not full classical singing". Measured on the
  lead singer (pajupilli's research/singer_head_resonance.md): the speech-fitted shapes give the larynx tube
  0.26 to 1.0 cm^2 by the vowel and the space above it 1.0 to 1.7 cm^2 on "ah" (3 to 4.6 times the tube; the
  tube rings as its own resonator from about 6 times, Sundberg 1974), with "ah"'s tongue root 0.64 cm^2 from the
  back wall. The baritone's third to fifth resonances lay at 3.0, 3.5 and 4.2 kHz with no cluster, and the first
  near 800 Hz on every vowel: the narrow pharynx and raised first resonance of a throaty voice (Laukkanen,
  Björkner & Sundberg 2006). Speech wants its fitted shapes; a classical singer holds the throat otherwise.
- Change: `puhuja.h`: `Synth::SingTract` and `Synth::setSingTract` (members `sing_`, `singOn_`, `singVelum_`,
  last in the class). `puhuja.cc`: `singThroat()`, called after `epilarynx()` at its three places when the
  setter was given anything: the larynx tube at one area on every vowel (`epiArea`) and its length (`epiLen`), the
  space above it at least `hypoArea` over `hypoLen`, the pharynx and a vowel's narrowing lying in the pharynx no
  narrower than `rootArea`; and the velum's port given to the line at least `velum` cm^2 while the mouth is open
  (nothing of it under a consonant's narrowing of 0.3 cm^2, all from 1 cm^2). `line.h`, `line.cc`:
  `VocalTractLine::setPiriform`, the piriform side branch (the one LINE_PIRIFORM_HZ makes) for one voice.
  All at 0 by default: speech and every singer that does not call it are bit for bit as before (checked on the
  singer's dry voice).
- Judged by: the tract's resonances computed from the traced area functions (PUHUJA_CAVITY_TRACE), and the
  sung voice's partials. Baritone "ah" at D3, the tube 0.45 cm^2 over 3.2 cm, the space 6 cm^2 over 3 cm, the
  root 1.2 cm^2, the larynx 1 cm lower: the resonances 565, 1330, 2785, 3730 Hz (before 790, 1280, 2985, 3490,
  4185), the third 2 dB over the first in the tract's own gain (before: 6 under). Not yet heard.
- For puhuja: as it is, a voice setting; the areas would belong to a voice preset's own table.

### 2026-12-08: the folds' drive for one voice (Synth::setFoldDrive)
- Motivation: with STRING_KAPPA 0.42 (the share of the air's pressure on the folds' surfaces that moves them,
  fitted for speech) the singer's folds open to 0.03-0.05 cm^2 and pass a mean 30 to 60 cm^3/s at a sung mezzo
  forte, peaks of 80 to 150: a quarter of what singers' flow glottograms show (mean 100-200 cm^3/s, peaks
  200-800), which in a teacher's terms is a tight, small-flow voice. Its flow falls 13 to 17 dB an octave, and
  the ring a classical voice has near 3 kHz has little to stand on, whatever the tract does.
- Change: `folds.h` `VocalFolds::Input::drive`, `larynx.h` `LarynxControl::drive`, `larynx.cc` (passed on),
  `string.cc` (the string folds use it in place of STRING_KAPPA when >= 0), `puhuja.h` `Synth::setFoldDrive`
  (`foldDrive_`, last in the class), `puhuja.cc` (`lc.drive`). -1 by default: the knob's, bit for bit as before.
- Judged by: the glottal area and flow (PUHUJA_STRING_TRACE) and the sung partials: at 1.0 the baritone's A2
  opens to 0.15 cm^2, peak flow 336 and mean 135 cm^3/s, the flow's 1.6-3.2 kHz octave 8 dB stronger against its
  fundamental; over a whole song the strongest partial of 2-4 kHz against the strongest below (Omori's singing
  power ratio) -19 dB for -25, the pitch as accurate. Uneven from note to note on single held notes (one E3 lost
  its highs). Not yet heard.
- For puhuja: a per-voice knob beside the fold mass; speech keeps the fitted value.

### 2026-12-08: the cover, and the shape as it is sung (Expr::cover, Synth::setShapeProbe)
- Motivation: the lead singer's resonance aims (SingerDesign.md 4.2 rows R1, R2; section 12 row 5): a trained
  singer places the tract's first resonance against the note's partials by the mouth's shape. `Expr::open` could
  only raise it (the vowel towards "ah"); nothing lowered it, which is what a man's voice does through its
  passaggio (the vowel closed and rounded, the larynx let down: the cover) and what any voice needs to step a
  resonance down off a partial. And the singer's practice needs the tract's shape as it is sung, to compute its
  resonances (before: only as text on stderr, PUHUJA_CAVITY_TRACE).
- Change: `puhuja.h` `Synth::Expr::cover` (last in the struct, 0 by default), `exprCover_`, `struct ShapeProbe`,
  `setShapeProbe`, `shapeProbe_` (the members last in the class); `puhuja.cc`: the expression line carries
  `cover`; in the shape's path, after `tall` and before `front`: the lips' opening x LINE_COVER_LIP (0.5) and
  their tube x LINE_COVER_LEN (1.4), the mouth's cavity x LINE_COVER_ORAL (0.85) at 1, and the tract
  LINE_COVER_LOW (0.6) cm longer (the larynx let down); the probe takes the time, the length and the 44 areas
  every 10 ms where the cavity trace prints them (reads only). With no expression line, or `cover` 0 and no
  probe set: nothing is computed, speech and the singer's default voice bit for bit as before (checked against a
  build without the lines).
- Judged by: the tract's first resonance computed from the probed shapes (chain matrices, as the voice coach's
  transfer function): the baritone's "ah" 547 Hz as sung, 485 Hz with the cover at 1, 613 Hz with `open` at 1.
  Not yet heard.
- For puhuja: `cover` as a vowel-colour control beside `open`; the probe as a debug API in place of the trace's text.

### 2026-12-08: the registers as mechanisms: the folds' thickness and coupling (Expr::thin, Expr::squeeze)
- Motivation: the string folds closed for 0.31 to 0.35 of the cycle at every pitch, level and voice
  (research/singer_head_resonance.md): a register was the folds' mass by pitch and nothing else, a falsetto
  could not be asked for, and a fortissimo's source had the same shape as a pianissimo's. Found on the way:
  the closed share is set by the contact's stiffness against the fold's own (a fold at rest on the midline
  spends its time either side by the two stiffnesses) and by the two layers' phase lag; the rest gap scaled
  (setAdduction, Expr::adduct) hardly moves it, the gap being a few micrometres; and a lower layer pressed
  past the midline stops the folds outright, a shut lower layer feeling no lung pressure in this model.
- Change: `folds.h` `VocalFolds::Input::restLow, restTop` (cm added to each layer's rest width), `depth` (x the
  medial surface's depth for the air), `shear` (x the layers' coupling), `collision` (x the contact's
  stiffness); `string.cc` uses them (each only when it differs from its neutral value). `larynx.h`
  `LarynxControl::thin, squeeze`; `larynx.cc` `FoldLarynx::step` turns the two into the five (knobs
  `LARYNX_M2_MASS` 0.7, `LARYNX_M2_APART` 0.007 cm, `LARYNX_M2_CLOSE` 0.8, `LARYNX_M2_DEPTH` 0.7,
  `LARYNX_M2_SHEAR` 1, `LARYNX_M2_COLL` 2; `LARYNX_SQ_SHEAR` 0.35, `LARYNX_SQ_COLL` 0.5, `LARYNX_SQ_APART`
  0.001 cm): thin, the thin fold (less mass, the lips parallel and a little apart, a stiffer and briefer
  contact); squeeze, the vocalis' work (the layers coupled more loosely, so that the upper lips part later than
  the lower meet, and the contact a little softer; on the thin fold it closes the lips' distance). `puhuja.h`
  `Synth::Expr::thin, squeeze` (last in the struct; `exprThin_`, `exprSqueeze_`), `puhuja.cc` (interpolated
  with the expression line, to `lc.thin`, `lc.squeeze`). Both 0 by default and with no expression line:
  the folds' step then takes the same path with the same numbers as before (checked: a tree with these code
  paths removed renders the same samples; see the entry's end).
- Judged by: the glottal area and flow (PUHUJA_STRING_TRACE). A baritone's D3 from pp to ff with the squeeze by
  the level: the closed quotient 0.31, 0.31, 0.38, 0.41, 0.44 (as built 0.33 to 0.35), the flow's first
  harmonic over its second 15.4 -> 10.6 dB (14.9 -> 14.7), over its fourth 33.0 -> 18.5 (31.2 -> 25.0), the
  normalised amplitude quotient 0.18 -> 0.08 (0.17 -> 0.14). A tenor's E4 to C5 thin with no squeeze: closed
  quotient 0.00 to 0.12, a leak of 3 to 7 cm^3/s, the first harmonic 13 to 23 dB over the second (10 to 15
  thick). Tried and left: the thin fold's layers coupled twice as stiffly (the folds start 0.6 s late or not
  at all), the lower lip alone drawn back or the upper alone (they do not start), the contact softened to 0.17
  for the squeeze (the closed quotient 0.49, but the voice's 2-4 kHz 10 dB weaker against the rest: a soft
  contact closes gently). Not yet heard.
- For puhuja: a voice-quality control beside creak and breathiness (a falsetto, a pressed or flow phonation);
  speech uses neither.

### 2026-12-08: a leap in the pitch line (Synth::setPitchSpeed, Shape::heldFrom, heldTo)
- Motivation: a yodel's flip between the registers is a leap with no glide. Between two sung vowels with no
  consonant between them ("ri-a") the pitch line moved from the first vowel's last keyframe (at 0.75 of it) to
  the second's first (at 0.25): a glide of 250 ms for a fifth, whatever the singer asked (measured: 1.8
  semitones still to go 120 ms into the note). The plan's speed limit for the pitch (PLAN_F0VMAX, 3.3 octaves
  a second) is a speaker's as well.
- Change: `puhuja.h` `Synth::Shape::heldFrom, heldTo` (the shares of a vowel between which its keyframes
  stand; -1: 0.25 and 0.75, as built) and `Synth::setPitchSpeed` (`planPitchVmax_`; -1: the knob's);
  `puhuja.cc`: the vowel's keyframes at those shares, with a second keyframe 10 ms inside a moved end (the line
  through two keyframes at one value does not swing out before the leap or past it), and the plan's speed
  limit for the pitch line. Unset by default: the same calls with the same numbers as before.
- Judged by: the sung pitch every 10 ms round the flip (a tenor's G4 to C4 on "ri-a"): at the old pitch to 10 ms
  before the note, at the new one 40 ms into it (before: 5 semitones off at its beginning, 1.8 off 120 ms in).
  Not yet heard.
- For puhuja: as it is; a speaker has no use for it.

### 2026-12-08: the head's resonances through puhuja's own interface (Synth::setHeadResonance)
- Motivation: the owner, 2026-12-08: "could you interface the head resonances use with puhuja's interface for it
  -- if there is one there already". puhuja has one, written there the same day after the singer's
  (`Synth::setHeadResonance(amount, db)`, the knobs HEAD_RES, HEAD_RES_DB, HEAD_RES_F, HEAD_RES_Q; in puhuja's
  working tree on 17750ae, not yet committed there): the six broad resonances after the voice that the singer
  laid on itself in JazzSinger::render (PJ_SINGER_HEAD).
- Change: `puhuja.h` (`setHeadResonance`, `headResonance`, the members) and `puhuja.cc` (`Synth::tick`, after the
  treble shelf and before the room tone), copied as they stand in puhuja; nothing of this copy's own. Off by
  default (HEAD_RES 0): speech and every other use as before. The singer calls it for a sung phrase
  (src/jazzsinger.cc take(): PJ_SINGER_HEAD x, PJ_SINGER_HEAD_DB) and no longer filters its own output
  (PJ_SINGER_HEAD_OWN=1: its own bank as before).
- Judged by: see SingerDesign.md 17 (the song's bands before and after the move).
- For puhuja: it is puhuja's; the next sync takes it from there.

### 2026-12-09: a nasal vowel sung with the velum lowered late
- Motivation: the owner's note on French singing (2026-12-08): in the classical school the soft palate stays raised
  as long as possible, "minimal, brief nasal coupling only at the very end of nasal vowels"; chanson, pop and jazz
  lean into the nasal vowels. The speaker lowers the velum as the vowel begins and keeps it down, which on a note
  of a second or more is a long nasal tone, weaker and duller than the notes around it.
- Change: puhuja.h `Synth::Shape::nasalHold`, `nasalLateMs`; puhuja.cc, the nasal vowel's event: the port is held at
  `nasal x nasalHold` and opens to the whole over the vowel's last `nasalLateMs` (a vowel shorter than that: nasal
  from its beginning). The defaults (1, 0) are the speaker's: speech unchanged. Set by the singer for French in
  the classical school (src/jazzsinger.cc take(): PJ_SINGER_FR_NASAL_HOLD, PJ_SINGER_FR_NASAL_LATE_MS).
- Judged by: see SingerDesign.md 17 (the nasal vowels' level through the note, before and after).
- For puhuja: a sung mode's own, as setSungNasalLead is; of no use to speech.

### 2026-12-09: a nasal vowel after a plosive keeps its port
- Motivation: found while measuring the entry above: French "dans" and "ton" sung on long notes had the port to
  the nose at 0 cm^2 through the whole vowel, "chant" at 0.25. After a plosive the vowel's own event is not added
  (the release's events stand in for it), and the release shuts the port: every nasal vowel after p t k b d g
  was an oral one, in speech as in singing.
- Change: puhuja.cc, at the end of the token's scheduling: after a plosive a nasal vowel's port is opened by an
  event of its own, `LINE_NASAL_VOWEL_AFTER_PLOSIVE_MS` (25) after the vowel's beginning (< 0: not, as before).
- Judged by: the port's area traced on "dans ton chant" (0, 0, 0.25 -> 0.25 on all three with the velum down;
  0.075 and the late opening with the classical hold); the singer's tests.
- For puhuja: worth taking: the French and Portuguese readers' nasal vowels after plosives ("temps", "content",
  "pão") are oral there today. Not judged on speech here.

### 2026-12-09: the hiss's fall limit on every voice; the per-phoneme lengths' table behind a lock
- Motivation: the hymn's quartet did not render the same twice from one binary (one thread: the same; each part
  alone: the same). `Synth`'s sample loop switched the line's fall tracking on (`line_.setFallTrack()`, the ʃ and
  s hiss's limited fall, SH agent30) behind a function-level `static bool tracked`: in a process with several
  voices only the first to arrive got it, by the threads' chance, and no later voice (a singer's next phrase,
  another singer) ever. The English reader's `perPh` map (DUR_CS_P_*) was filled by whichever thread came first,
  without a lock.
- Change: puhuja.cc: `setFallTrack()` on every voice whose fall limit is on (it only sets a flag). english.cc: a
  mutex round the `perPh` table.
  puhuja.cc's reduced vowels' `tab` and grid.cc's `massMul` table: filled once behind `std::call_once` (the
  thread sanitizer's finding; the values were the same from every thread).
- Judged by: the quartet rendered twice (see SingerDesign.md 17, 2026-12-09).
- For puhuja: a single voice per process there, so nothing changes; worth taking for any use with several
  `Synth` objects.

### 2026-12-09: the voice's per-token switches per thread
- Motivation: the same hunt as the entry before, and its real cause. `vowWordSel`, `gWord1`, `vqCsNow`,
  `gRedTongueW/LipW/JawW`, `vqFemale` ("the voice of this process"), `vqCsScale`, `vqfScale` (and the trace's
  `cavityLastIndex/B`) are globals that `Synth::setVoice` and `Synth::emit` set for the voice at hand. pajupilli
  sings several voices at once, each phrase on its own thread: a quartet's bass planned its vowels with the
  soprano's `vqFemale` whenever her thread had set it last, and the other way round. A four-part score of four
  notes rendered differently on every run (one thread, or the silent rehearsal off: the same).
- Change: puhuja.cc: the eight declarations `thread_local`. A phrase is planned and sung inside one call on one
  thread (src/jazzsinger.cc take()), which sets the voice first.
  `Synth::setVoice` puts the per-token switches to their rest, so a voice does not begin from where the voice
  before it on the thread left them.
- Judged by: the four-part probe and the hymn rendered repeatedly (SingerDesign.md 17, 2026-12-09).
- For puhuja: nothing changes with one voice on one thread; needed before any use with voices in parallel.

### 2026-12-09: each voice's own switches, held on its thread while it works
- Motivation: after the entry before, the hymn's quartet still came out one of three ways (one voice, one or two
  phrases at a time), its plan the same in every run. A voice's switches on its thread could still change in the
  middle of its phrase: when a table a voice needs is made the first time it is asked for (a practice table, a
  resonance plan), the singer asking makes it on its own thread with voices of its own, whose `setVoice` and
  tokens set the thread's switches; the phrase in progress then went on with theirs. Which singer asked first, and
  in which of its phrases, was the threads' timing.
- Change: puhuja.h: `Synth::Switches` (the per-token switches as one voice's), `switches_`, `switchDepth_`;
  puhuja.cc: `threadSwitches()`, `setThreadSwitches()`, and `Synth::SwitchesHeld`, which the outermost `push()`,
  `finish()` and `pull()` hold: the voice's own switches are put on the thread, taken back after, and the thread's
  left as they were. `setVoice()` sets the voice's own (its rest, the female switch) and changes the thread's only
  inside a call that holds them.
- Judged by: the hymn rendered six times, each singer written alone: the same every time (before: three ways in
  one singer); two-voice probes, women and men: the same as before to the bit.
- For puhuja: per-voice state on the Synth, not the thread; the globals could go into it outright.

### 2026-12-09: the female knobs chosen by the voice at hand, not by the first voice
- Motivation: found on the same hunt. Six knobs with a female value were read into a function's `static` by
  whichever voice came there first: `EN_ACC_PITCH_AT[_F]`, `EN_ACC_DIP_ST[_F]` (english.cc), `F0_DIP_AT_VL_CS[_F]`,
  `F0_DIP_RATE[_F]`, `F0_FALL_SHARP_CS[_F]`, `F0_RISE_SHARP_CS[_F]`, and `LINE_TR_D_SEX`'s switch (puhuja.cc). In
  one process every voice had the first one's values: with women and men singing together, by the threads' timing.
- Change: both values kept in statics (the female's defaulting to the shared knob's, as before) and the one used
  chosen by `female_` at the time; `LINE_TR_D_PRESS` by the voice's own switch.
- Judged by: reading; a process of one voice is unchanged.
- For puhuja: the same; a process that speaks with both voices (a dialogue) had the same fault.

### 2026-12-09: a sung note's pitch reached and left where the singer says
- Motivation: the owner, after listening: "sometimes it sounds a bit sluggish or too slow in
  portamento-intonation". A sung vowel's pitch anchors at `Shape::sungAt` and `sungEndAt` (8 ms from its ends,
  2026-11-25), but the pitch line passes only through keyframes, and a vowel's first and last stand at a quarter of
  it from its ends: the pitch went from three quarters of one vowel to a quarter of the next. Measured on the
  planned line: 70 to 125 ms (10-90 %) for a tone to an octave on notes of half a second; where no consonant
  hides it (a vowel straight after a vowel, "O a-bide"), heard as 130 to 160 ms whatever the step, 240 ms on
  the hymn's notes of 0.75 s. The pitch speed limit (PLAN_F0VMAX) was not what held it: 3.3, 8 and 20 oct/s
  planned the same line.
- Change: puhuja.cc `Synth::insertKnot` (puhuja.h): a keyframe at a time between two, the pitch-to-be there and
  the other parameters on the straight line between its neighbours, no formant point (`edge`). The vowel case
  puts one at `sungAt` (unless `heldFrom` placed the vowel's first keyframe itself, a melisma's step or a
  flip) and one at `sungEndAt` (unless `heldTo`), the latter going in with the next sound's first keyframe
  (`pendingKnotT_`, in `addKeyframe`). Only a vowel with both `setPitch` and `setPitchEnd` and `sungAt` set, the
  singer's; speech never sets them, so it is unchanged. `SUNG_PITCH_KNOTS=0`: as before.
- Judged by: the sung pitch on a test of leaps (a tone to an octave, mezzo, no vibrato): between vowels
  130-160 ms -> 12-34 ms, which the singer then times as a melisma's step (jazzsinger.cc, 44-88 ms); through
  an l 50-110 -> 48-68 ms; a melisma's steps unchanged.
- For puhuja: a pitch line with its own anchors (a keyframe list for the pitch alone) would do it without
  the knots touching the other parameters' curve.

### 2026-12-09: a sung note neither sinks after it is reached nor swings past it
- Motivation: the owner: "sometimes in intonation the singing goes too low and needs to recover, often slowly
  -- it would be nice if it didn't do that". Measured on the singer alone against the written notes (Après un
  rêve, mezzo and soprano; Gute Nacht, baritone and tenor): long notes began 50 to 115 cents flat and came up over
  0.4 to 0.9 s (the mezzo's Eb5 at 138.5 s, -55 c for 0.65 s; the last C5 at 159.4 s, -115 c for 0.7 s). The
  singer asked the right pitch and the folds followed their target: the target itself, puhuja's pitch line, sank.
  Two causes, with the knots above in place:
  1. The micro-intonation onset keyframe (after a voiced obstruent 0.5 st low, after a voiceless one 0.8 st
     high, `kOnsetDipVoiced`, `kOnsetRiseVoiceless`) stands at 0.05 of the vowel: 7 ms into a spoken vowel, 170
     ms into a 3.4 s sung one, after the note's knot at `sungAt` and before the vowel's keyframe at a quarter.
     The line went to the note, back down to the dip and up again over most of a second.
  2. The keyframe spline (Catmull-Rom) carried a leap's slope through the knot where the note is reached and
     swung past the note until the vowel's next keyframe: a fifth down into the last note, 115 cents under it.
- Change: puhuja.cc, the vowel case: a sung vowel's onset keyframe (`Shape::sungAt` set) at no more than half
  of `sungAt`, on the way into the note (`SUNG_ONSET_AT_REACH`, 1; 0: as before). `Synth::splineAt`, the
  pitch (kF0Mul) of a voice with `setPitchSmoothing` set (only the singer's): Fritsch-Carlson slopes, flat where
  the line turns or stands still on either side of a keyframe and no steeper than three times either side's, so
  it never passes its keyframes (`SUNG_PITCH_MONOTONE`, 1; 0: as before). Speech sets neither and is unchanged.
- Judged by: the four renders, the pitch tracked against each written note (vibrato smoothed over 180 ms): no
  note left that sinks under -20 c in its first 0.3 s (before: the Eb5, the C5, the Bb4 at 48.4 s, G4s at 24.2,
  76.1, 128.1 s); what remains flat is the end of a note going into the next or into a breath. The worst tenth
  50 to 150 ms into the notes: mezzo -52/-44 -> -36/-28 c, soprano -48/-41 -> -31/-26, tenor -29/-18 -> -20/-16,
  baritone -26/-15 -> -17/-14; the medians -7..-8 -> -2..-5 c (French), -2 -> -2 (German). Tests: the singer
  groups pass; voice_oohs's onset check fails as before. Not heard yet.
- For puhuja: speech's micro-intonation keyframe could stand at a time in ms rather than a share of the vowel,
  and the pitch spline could be monotone for every voice (a rise over syllables then never overshoots either).

### 2026-12-10: fry as a field of the expression line
- Motivation: the singer's design (SingerDesign.md 3.5, step 6) has the vocal fry (M0) as a mechanism of its own:
  a popular singer's creaky onset and creaky release, and the creak of a bass under his range (the oktavist's
  Strohbass). Speech's creak is planned by the phrase (LINE_CREAK_*, CREAK_END_*) and cannot be asked at a chosen
  moment of a note.
- Change: puhuja.h, `Synth::Expr::fry` (0 .. 1, interpolated like the other fields, `exprFry_`); puhuja.cc, after
  `setDiplo`'s subharmonic: x fry, the creak's irregularity + LINE_CREAK_JITTER x LINE_FRY_IRR (1.5), alternate
  cycles' pressure +-LINE_FRY_DIPLO (0.35), per-cycle tension and pressure deviations LINE_FRY_JIT (0.04) and
  LINE_FRY_SHIM (0.15), the breath x (1 - LINE_FRY_PS, 0.45), the medial squeeze + LINE_FRY_SQ (0.8), the thin
  mechanism let go. Only with an expression line and fry over 0.001: speech is unchanged.
- Judged by: a bass's held A2 and E3 at fry 0 / 0.5 / 1: the half-pitch subharmonic -54 / -32 / -21 dB under the
  fundamental, the alternation's 1.5 f0 partial -48 / -14 / -7 dB, the cycle-to-cycle jitter 0.9 / 2.3 / 5.6 %, the
  level -0 / -0 / -3 dB at A2 and -0 / -4 / -9 at E3; the pitch 2 % (35 cents) low at full fry. Not yet heard.
- For puhuja: the same field could carry speech's phrase-end creak (a planned envelope through setExpression).

### 2026-12-10: the first breath held before the first sound

`Synth::setFirstBreath(ms, cm3, holdMs)`: a third, optional argument, the breath held that long after it, silent
(whole 15 ms stops added to the ones the inhale takes), before the first sound. Motivation: pajupilli's singer takes
a quick breath through the release of a phrase that ended on t, k, p or d; it came just before the next phrase, at
the end of a gap of 0.64 s, with 0.45 s of silence between the release and it, and the owner heard the change as "a
little better but not perfect". The breath now begins at the release and is held until the phrase begins. 0 (the
default): as before, nothing else changes.

### 2026-12-12: the chest apart, a radiator of its own
- Motivation: the singer's voice leaves the body at several places (SingerDesign.md 11.5): the owner, 2026-12-06, "I
  can hear a person speaking close to me -- I can hear their chest sound from a different direction than their 'mouth
  voice'". The trachea's walls already moved with the pressure under the folds (LINE_TRACHEA_RADIATE, 0: off) and
  could only be summed into the one output; the room needs the chest's sound apart, to place it under the mouth.
- Change: `VocalTractLine::setChestApart(on, lpHz)` / `chestOutput()` (line.h, line.cc): the trachea's wall flow
  through two low-passes at lpHz at the substep rate, averaged and differentiated at the output rate as the mouth's
  flow is, and not added to `output()`; nothing computed while off. `Synth::setChestApart(gain, lpHz, hpHz)`, and
  `pull(out, n, chest)` (puhuja.h, puhuja.cc): the chest's samples beside the voice's, at the line's output gain x
  gain, under hpHz cut by two poles (the walls also move with the lungs' slow pressure, a rumble the mouth does not
  have). Speech: unchanged (off unless called; `pull(out, n)` as before).
- Judged by: held vowels, the chest at the fundamental's band against the mouth's at gain 1: -25 dB on a baritone's
  C3-G3, -37 on his C4-G4, -28 on a mezzo's C4-G4; the bands above falling about 20 dB an octave; the slow rumble 59 to
  67 dB under the voice after the 80 Hz cut. The level is the singer's (pajupilli's PJ_SINGER_CHEST); the ear's.
- For puhuja: the same call; a speaker heard close by (a voice assistant at arm's length) could place it too.

### 2026-12-12: the folds' driving pressure readable

**Why.** The singer's subglottal pressure was to be measured against the voice science's figures (speech 3-6 cmH2O,
moderate singing 7-15, loud opera 20-40; about 6-9 dB a doubling; the pitch's rise with the pressure), and the
synthesizer did not show it. **What.** `Synth::lastSubglottal()` (puhuja.h): the pressure driving the folds at the last
tick (`lc.ps`, dyn/cm^2, with the line level, the expression's press and the onset's and ending's changes), kept in
`lastPs_` just before the larynx steps with it (puhuja.cc). Nothing else changes: the
output is the same sample for sample. The singer's `PJ_SINGER_PSUB_DUMP` reads it.

### 2026-12-12: ring, nasal and grit as fields of the expression line

**Why.** The owner's notes on word-level delivery: singers switch twang (the narrowed epilarynx), the nasal port and
the false folds' growl for a single syllable ("injecting AES narrowing on keywords", "micro-distortion for just the peak
vowel"), not as one setting for a song. The epilarynx's area and the velum were set once a take (`setSingTract`), the
subharmonic once (`setDiplo`). SingerDesign.md's palette rows 8, 11 and 12 (ring, nasal, grit) need them per moment.
**What.** `Synth::Expr::ring`, `nasal`, `grit` (puhuja.h), interpolated like the other fields (puhuja.cc). ring: on the
planned line shape, after the throat (`singThroat`), the larynx tube's area that share of the way in log area to
`LINE_RING_AREA`, 0.3 cm^2, a twang's (never widened; first tried as x (1 - 0.6 ring): at a word's 0.3 the tube
18 % narrower, and the stressed words measured no brighter than the others);
nasal: cm^2 more of the port to the nose, through `LINE_VELUM`'s scale as `setSingTract`'s velum, shut where the mouth
closes for a consonant as that one is (it now also opens without a sing tract set); grit: added to `setDiplo`'s
alternation at that moment. All at 0 (the default): the output is the same sample for sample. Only the planned path
(singing) reads ring and nasal; speech's interpolated shapes do not. Judged by measurement (the singer's word-level
delivery, SingerDesign.md 3.5).

### 2026-12-13: the piriform recesses beside the trained throat's tube, not in it

**Why.** puhuja's piriform notch (LINE_PIRIFORM_HZ 4300, _F 4800, a side branch 1.5 cm above the folds; approved on
speech, "I like the piriform") was first kept off here: in Gute Nacht it took the singer's 2-3.5 kHz down 7.9 dB and in
Abide with me 11.1 dB. The owner heard it: "piriform feels a bit strange, it felt good on speech but here it is
strange", "perhaps it was integrated in a wrong way". It was: the trained throat (`setSingTract`, every classical
singer, both pieces) makes the larynx tube 0.45 cm^2 over 3.2 cm (the man's), so 1.5 cm is inside the tube that makes
the singer's ring, where a side branch tears into it. The recesses lie beside the tube and open at its top (Dang &
Honda 1997). The same branch at 3.2 cm (PJ_SINGER_PIRI_HZ 4300, _AT 3.2, _CM3 2) left Gute Nacht's 2-3.5 kHz -0.6 dB
and 3.5-5 kHz -1.2, the trough speech's notch was made for.
**What.** `line.h`, `line.cc`: `VocalTractLine::movePiriform(at, female)`, setFemale's piriform (its knobs, now read
there) at `at` cm; setFemale calls it at LINE_PIRIFORM_AT. `puhuja.cc` `setSingTract`: with a tube length (epiLen)
and no piriform of the singer's own, the voice's recesses moved to the tube's top. LINE_PIRIFORM_HZ / _F back to
upstream's 4300 / 4800 (the copy's own 0 of the sync above dropped). Speech and a singer without the trained throat:
upstream's notch at 1.5 cm, as puhuja. For puhuja: setSingTract is the copy's, so this belongs with it when ported.
**Judged by.** The bands above: this build renders Gute Nacht band for band as the 3.2 cm test. Listening (30 s, the
voice from 2 s): `listen/1213/sync-gutenacht-moved.wav` and `sync-hymn-moved.wav` against `sync-*-sync.wav` (no notch)
and `sync-*-piriform.wav` (the notch inside the tube). Heard 2026-12-13 on Gute Nacht: "moved sounds better"; the hymn (its 2-3.5 kHz -0.9 dB, -11.2 inside the tube; the
other bands within 0.9 dB): "moved is better".

### 2026-12-13: the folds' thickening on for every voice, as upstream

**Why.** Upstream has had the thickening on since 2026-11-29 (STRING_BULGE 1, STRING_BULGE_HZ 1200, the female 2400:
"for man and woman: new2"); this copy kept it off (0, 600 Hz) because at 600 Hz it rang in the soprano's sung range,
and only the tenor thickened (his own, by setFoldBulge, 1 at 600 Hz). At upstream's 1200 / 2400 Hz the ring lies above
the sung pitch. The owner (2026-12-13, "can we have STRING_BULGE in the main puhuja, too?", then "let's try bulge on
and off") heard Gute Nacht (baritone) and Abide with me (soprano, contralto, tenor, two basses) both ways: "bulge is
ok, sounds like singers should exercise again for intonation".
**What.** `string.cc`: STRING_BULGE 0 -> 1, STRING_BULGE_HZ 600 -> 1200; `tuned_defaults.h`: STRING_BULGE_HZ@f 2400
(upstream's line). The tenor keeps his own (setFoldBulge). Speech and every singer but the tenor change. Now every
knob this copy holds equals upstream's `4c8b0c8`.
**Judged by.** Listening: `listen/1213/bulge-{gutenacht,hymn}-{off,on}.wav` (30 s, the voices from 2 s): "bulge is ok"
(2026-12-13). Measured over the whole songs (with the piano): -0.06 / -0.14 dB, 0.1-0.2 dB less above 1 kHz. The
singers' practised tables (src/singer_data.h, singerdyn_data.h, singervowel_data.h, singerintone_data.h) are the
old folds': practised again after this.

### 2026-12-14: a sung vowel's edges in ms, not shares of its length

**Why.** The line tract asks for a vowel's own shape over a share of its length (0.3 to 0.7 of it) and leans its
shape toward the next consonant's place over its last third (TRANS_ANT_FROM 0.676, TRANS_ANT_MIX 0.47, the female
0.64): speech's, where a vowel is 60 to 200 ms and those shares are 20 to 60 ms. A sung vowel is held: a mezzo's "la"
on G4, 2.4 s before an l, took 0.6 s to open into the vowel (the level 6 dB up over them) and sang its last 0.8 s
most of the way to the l's place, 6 dB under the vowel (the second partial 7 dB down, the fundamental under 2); a
3.5 s one the same at the same shares (0.9 s, 1.1 s). Every long note bulged, whatever level the singer asked, and
the next note began off the line (the owner, 2026-12-14: "interpolating the loudness within notes wrongly, ending in
loudness ramping up wildly and then the next note is off from the line"). The same kind as the nasal's lead
(2026-12-08).
**What.** `Synth::setSungVowelEdges(refMs)` (puhuja.h, `sungVowelRefMs_`); in puhuja.cc's vowel case, when set, a
vowel longer than refMs keeps the edges of one that long: its shape's demand from 0.3 x refMs after its beginning to
0.3 x refMs before its end (not before a w's ramp), the anticipation over the last (1 - TRANS_ANT_FROM) x refMs. The
singer calls it with PJ_SINGER_VOWEL_EDGE_MS, 200 (0: speech's shares). Not called: as before. Speech unchanged.
**Judged by.** The sounded level through the held note (dry, 0.1 s steps): open within 0.1 s (was 0.6 s), level to
its end within 1.5 dB (was a 6 dB step down at 0.67 of the note). Listening pairs to come.
**For puhuja.** As it is (a singing mode's call, with setSungNasalLead).

### 2026-12-14: the singers' own fold coupling (Synth::setFoldShear, LarynxControl::shearX)
- Motivation: after the merge of 2026-12-13 (STRING_SHEAR 6.508 -> 2, fitted to speech) the singers' folds stopped
  oscillating in song. Après un rêve's soprano went silent in the middle of her first phrase (8.5 to 12.7 s, 17 of the
  first minute's 58 notes 12 dB or more under the level meant), the mezzo lost 2 notes, and a soft phrase start a few
  dB under mezzo forte did not set the folds going (the mezzo's phrase at 16 s, 55 dB under). Bisected over builds to
  the merge; reverting STRING_SHEAR alone (env) brought every note back; LINE_TRACT_F 1 helped the women in part;
  STRING_REVFLOW, LARYNX_CYCLE_INTERP, LINE_IFACE_HMEAN, GESTURE_SNAP, LUNG_DRAIN_MUL, LARYNX_SRC_SHELF2_DB did
  not. The owner: "feel free to separate singers from speakers".
- Change: larynx.h LarynxControl::shearX (1), applied in larynx.cc to VocalFolds::Input::shear after the registers'
  own factors; puhuja.h Synth::setFoldShear(x) sets it per voice. Speech: unchanged (1). The lead singer sets it with
  PJ_SINGER_FOLD_SHEAR_X (jazzsinger.cc), its value chosen by a sweep of the coupling on the silent notes, the
  bursts of Gute Nacht's falling steps and the nine voices' held-note evenness (VocalResonance.md).
- Judged by: a sweep of STRING_SHEAR on pj_r38 (2026-12-14): 2 / 2.5 / 3 / 4 / 5 / 6.508. Silent notes in the
  soprano's first 24 s: 7 / 0 / 0 / 0 / 0 / 0; the mezzo's first minute: 2 / 0 / 0 / 0 / 0 / 0. Gute Nacht's bursts
  (the review session's repro): 13 / - / 6 / 6 / 6 / 7. Nine voices' held-note evenness (tools/evenness.py, 0 best):
  3.3 / - / 4.9 / 5.8 / 6.9 / 7.9, the countertenor's top D5 flat by 23-83 c at 2.5 and up to 182 c at 3. Chosen:
  2.5 (x 1.25) for the singers, the countertenor at puhuja's 2 (PJ_SINGER_FOLD_SHEAR_CT). Not yet heard.
- For puhuja: a per-voice coupling knob, or a singing mode that keeps the stiffer coupling.

### 2026-12-16: four code-audit bug fixes in `puhuja.cc` and `langreader.cc`
- Motivation: code audit found four concrete bugs affecting singing breaths, short held-edge vowels, default larynx construction, and Italian/German UTF-8 ordinal spelling.
- Change:
  1. `puhuja.cc` (`Synth::Synth`): construct `larynx_ = makeLarynx(carrier_)` instead of hardcoding `Carrier::Physical` while `carrier_` defaults to `Carrier::String`.
  2. `puhuja.cc` (`Synth::breathPoint`): size the pause `stops` (and `PUHUJA_BREATH_TRACE` output) from `nextInhaleMs_` rather than the un-overridden `ms` so `setFirstBreath()` durations do not overlap the first note or insert spurious silence.
  3. `puhuja.cc` (vowel keyframe builder with `Shape::heldFrom` / `Shape::heldTo`): bound `in` to at most `0.5 * ((c - w) - a)` (and skip when `<= 1e-6`) so short vowels never append keyframes out of chronological order.
  4. `langreader.cc` (Italian and German ordinals): compare `"tré"` and `"ßig"` using their 4-byte UTF-8 lengths instead of 3, avoiding corrupting UTF-8 on `23º`/`33º` and mispronouncing `30.` (`"dreißigte"` -> `"dreißigste"`).
- Judged by: static inspection and compilation/test verification.
- For puhuja: all four are standalone bug fixes suitable to carry straight upstream.

### 2026-12-16: port upstream puhuja code-audit bug fixes (`d352fa4`, `4bb6536`, `150a358`)
- Motivation: bring in the three rounds of upstream puhuja bug fixes (DSP core, vocal folds, transmission line, synthesizer event/plosive/pause scheduling, and English/multilingual readers) while keeping all of pajupilli's singing customizations (`vqcs`, `setSungVowelEdges`, `setFoldShear`, etc.) intact.
- Change: 3-way merged upstream `49d6b7c..150a358` across 16 shared files (`block.cc`, `english.cc`, `english.h`, `folds.cc`, `grid.cc`, `inflate.h`, `langreader.cc`, `larynx.cc`, `line.cc`, `line.h`, `params.h`, `prosody.cc`, `puhuja.cc`, `puhuja.h`, `string.cc`, `tract.cc`). Key fixes include:
  - DSP/folds/tract: converging-glottis Bernoulli pressure on mass 2 (`folds.cc`), anchor zeroing before/after smoothing and reversed-flow glottal separation pressure (`string.cc`, `block.cc`), `PulseLarynx` phase wrap (`larynx.cc`), `lipCapLn_` glide outside constriction branch, Re-lag decay/reset, `LINE_IFACE_HMEAN` orifice/jet scaling, `hfF2Bw_` factor and tract length floor (`line.cc`), plus bounds/safety fixes (`grid.cc`, `inflate.h`, `params.h`, `prosody.cc`, `tract.cc`).
  - Synthesizer (`puhuja.cc`, `puhuja.h`): `eventFields()` coverage, post-plosive state/event forwarding (including `Cls::Stop` pressure cut, `Ph::H`, `vqcs`, `lineTrill`, nasal/fric-Re/press), pause `relaxAt_`/`pauseEventT_` ordering and voicing check, `emitAffricate()` clearing `prevWasPause_`/`relaxAt_` and wiring `LINE_JH_INIT_FRIC_AG`/`LINE_CHI_AG`, Line soft-onset `e.ag >= 0` guard, honoring `Shape::place`/`shapeAs`/`length`/`level` in `emitPlosive()`, schwa F2 fallback, `back` `slitDelay`, `narrow.ac = rel.ac`, and `Shape::tap` (keeping single alveolar tap `ɾ` distinct from trilled `r` during adjacent-consonant merging).
  - Frontends (`english.cc`, `english.h`, `langreader.cc`): unit/abbreviation ordering, single-letter initial handling, short ALL-CAPS words, quote/newline `speechTag_` & `inQuote_`, decimal/comma/negative/decade numbers, `applyForeign()` distinct hits, UTF-8 breath planning, `"the"`/`"to"` before `planBreaths()`/`durations()`, `EN_FLAP_CS`, `-dict` `userGiven`, `erMed` share fallback, and `langreader.cc` sonority/geminate/liaison/lowercase fixes.
- Judged by: verified upstream in puhuja (`make -j && make test && make asan` passed on `150a358`); pajupilli build/test/listening pending local compile.
- For puhuja: already upstream in commits `d352fa4`, `4bb6536`, and `150a358`.

### 2026-12-16: sung-note f0 onset fixes (`SUNG_ONSET_FIX`, `SUNG_F0_MONOTONE`)
- Motivation: a 4 s sung note drifted -77 c / +113 c over its first 0.8 s (OrchestraReview Voices #3). Two
  causes: the pitch knot inserted at `sungAt` after a rest kept the stale rest pitch until 0.25*dur (the
  pitch-anchor loop took `kf.t > tc` strictly, so a knot exactly at `tc` was skipped), and the Catmull-Rom f0
  spline overshot across the 250:1 spacing between the onset knot and the 0.25*dur held-vowel keyframe.
- Change: `puhuja.h` gains `Keyframe::sung` (a keyframe part of a sung note). `puhuja.cc` `Synth::emit`:
  `isSungVowel` (a token with a pitch target and `Shape::sungAt >= 0`) marks every keyframe at/after the
  vowel's `t0` as `sung`; `insertKnot` and `addKeyframe`'s pending knot are marked at creation. `emit`'s
  pitch-anchor loop under `SUNG_ONSET_FIX=1` (default) sets `kf.p[kF0Mul] = target * kf.f0Mod` for
  `kf.t >= tc` on sung notes, so the knot after a rest lands on pitch at 8 ms; `0`: strictly `> tc` as
  before. `startSegment` under `SUNG_F0_MONOTONE=1` (default) applies the existing monotone tangent clamp
  (flat at a local extreme, slopes limited to 3x the secant — the `kAV` voicing-level clamp) to the `kF0Mul`
  segment when either endpoint is `sung`; `0`: the cubic as before. Speech is untouched: no speech keyframe
  carries `sung`, so both knobs read false paths for speech.
- Judged by: static inspection and the clean build; the drift measurements are the review's
  (OrchestraReviewFixes.md batch 29 #15). Listening on long sung notes pending.
- For puhuja: a knob pair plus a `Keyframe` flag; would go in natively as part of the sung-note support
  (`setSungVowelEdges`'s territory).

### 2026-12-18: the singers' per-cycle shimmer (Synth::setCycleVariation) and the squeeze's coupling (LARYNX_SQ_SHEAR 0.45)
- Motivation: cracks and squeaks in the singers after the puhuja syncs of 2026-12-16/17 (the author). Measured on
  the lead singer alone (PJ_SINGER_DUMP): (1) the low men's voices rough: puhuja's per-cycle shimmer, a step of the
  lung pressure at every closure of 2.8 % (LARYNX_CYCLE_SHIMMER 0.028, fitted to speech; the female voice's
  LARYNX_CYCLE_SHIMMER_F 0, none) is taken up by the folds under D3 into 3 to 7 % jitter from one cycle to the next
  (a bass's E2 5.1 %, its C#3 1.4 %; a trained voice under 1 %): in a sweep of all eight voices at pp and f on
  la/lee/loo, 51 of the profondo's, bass's and baritone's 144 notes over 3 %, 7 unstable; the upper voices clean.
  Present at the 2026-12-14 build as well. (2) the squeak: the baritone's D4 "wie" at forte in the Winterreise
  passaggio test fell out of its colliding oscillation at the w into a near sine 200 cents sharp, 30 dB under the
  note, for 350 ms (the thick fold's coupling at a forte squeeze, x 0.35 per unit, too weak since STRING_SHEAR 2);
  LARYNX_SHEAR_MIN 0.62 (2026-12-17) shortened it, not gone.
- Change: puhuja.h `Synth::setCycleVariation(jitterX, shimmerX)` scales LarynxControl::cycleJitter / cycleShimmer
  for one voice (puhuja.cc, where lc.cycleJitter / lc.cycleShimmer are set). Speech: unchanged (1, 1). The lead
  singer calls it with PJ_SINGER_JITTER_X 1, PJ_SINGER_SHIMMER_X 0.25 (jazzsinger.cc). larynx.cc LARYNX_SQ_SHEAR
  0.35 -> 0.45 (the squeeze is singing only: speech unchanged); LARYNX_SHEAR_MIN kept as a safety.
- Judged by: the sweep (tools-free, scratch): rough notes 51 -> 14, unstable 7 -> 3, the men's jitter under D3
  2.9-4.2 % -> 1.4-2.3 %, women unchanged; the shimmer x 0 / 0.1 / 0.25 / 0.5 / 1: 9 / 13 / 20 / 22 / 51 rough.
  The D4 squeak: 350 ms (as it was), 180 ms (shimmer alone), 50 ms, the w itself (with LARYNX_SQ_SHEAR 0.45).
  registers_yodel's closed share pp -> ff 0.38 -> 0.40 before, 0.38 -> 0.44 now (the check asks +0.07). Gute Nacht's
  first 40 bars: pitch flips 9 -> 5. Listening pairs listen/1218/. Not yet heard. The practised tables (intonation,
  dynamics) predate 2026-12-16 and miss by up to 260 c on the baritone's soft D4 (PJ_SINGER_INTONE_PROBE): to be
  practised again on this voice.
- For puhuja: a per-voice variation scale (a singing mode, or the voice preset's cycleShimmer for a trained voice).

### 2026-12-22: the pitch controller's cycle mark on a soft note's shallow flow
- Motivation: the lead singer's soft held note stayed ~115 cents sharp for its whole length
  (tools/test.py lead_singer, the line at velocity 30; the same line at 100 settled within
  cents). The controller times cycles from the flow's dip under half its mean; a soft note's
  flow is nearly sinusoidal and may never halve, so it got no cycle marks and held whatever
  correction the scoop into the note had left. With the ear off the same note sat at +17 c
  (the practised tension alone), with the tension known off at -3 c: the ear, not the table.
- Change: larynx.cc (the cycle mark in Larynx::step): the arming dip is under half the mean
  or under the mean by 0.4 of the flow's own swing (physVib_), whichever is higher. On a
  full, pulsatile flow the two agree (a pulse's mean absolute deviation is ~its mean), so
  speech and loud singing are unchanged; no new knob.
- Judged by: the test line rendered before and after: at velocity 30 the held G4 read
  +112..+117 c from 3.0 to 4.1 s before, -1..-3 c after; at 100 unchanged (-1..-5 c).
  tools/test.py lead_singer, choir, voice_oohs, choir_pad: all pass. Not yet heard.
- For puhuja: the same swing-relative arming in the native cycle timing.

### 2026-12-25: the whole vibrato again (VIB_DECOUPLE_PITCH off)
- Motivation: tools/test.py singer_never_vibrato and finnic_singing had failed since the physics upgrade of 2026-12-18: a held A4 swung
  12.1 cents either way for the 31.4 of SingerDesign.md.
- Cause: VIB_DECOUPLE_PITCH (from puhuja's f4b942d) gives the pitch control the note's centre (LarynxControl::f0Track), but the pitch it
  measures has the vibrato in it: it corrected the vibrato away.
- Change: puhuja.cc, its default 1 -> 0. Only a voice with an expression line and a vibrato is touched: speech has none.
- Judged by: 31.4 cents and 10.3 at a limit of 10; Finlandia 8.3 -> 15.4. Two songs' held notes, half the swing: soprano 7.8 -> 16.4 cents,
  baritone 11.5 -> 16.4; off the note 2 cents before and after.
  Heard: the owner, a soprano and a baritone: after is better in both (listen/1225/vibrato-*).
- For puhuja: the same default.

### 2026-12-24: the singers' fold coupling as an absolute value (Synth::setFoldShearTo)
- Motivation: PJ_SINGER_FOLD_SHEAR_X 1.25 was set with STRING_SHEAR 2 (2026-12-14: 2.5). Speech's went to 5.2 (the woman 3.5) and
  the men sang at 6.5: the baritone's opening F4 of Gute Nacht at p 26 dB under the rest and 224 c flat, his F3 with
  period doubling (the half pitch 9 dB under), the countertenor's C#5 and E5 cracked.
- Change: string.h/.cc stringFoldShear(female), the coupling as built; puhuja.h/.cc Synth::setFoldShearTo(shear), shearX = shear
  over it. larynx.cc: the floor LARYNX_SHEAR_MIN acts on what the register and the squeeze leave, before shearX, 0.62 -> 0.496
  (the same floor for the women's 1.25). Speech: unchanged. The singer (jazzsinger.cc): the men 3.5
  (PJ_SINGER_FOLD_SHEAR), the women 4.375 as they were (PJ_SINGER_FOLD_SHEAR_W), the countertenor 2.5 (PJ_SINGER_FOLD_SHEAR_CT);
  PJ_SINGER_FOLD_SHEAR_X is gone.
- Judged by: three note sequences at p, mf and f, the notes silent, over 15 c off (the vibrato's centre) or with the half pitch
  over -25 dB: the four men 15 -> 6 of 366, the countertenor 20 -> 10 of 78. The Winterreise passaggio at p, mf, f: none
  off pitch, the half pitch 29 dB or more under. The women sample-identical. 26 singer groups: singer_ranges' passaggio
  at p passes now; it flags a bass E2 instead, by its pitch detector alone (the note 2 c off, the half pitch -44 dB).
  Left: the countertenor's D5 40-53 c flat, his E5 cracked at mf and f. Heard: the owner, the baritone at p on
  Winterreise's words: "soft-baritone-after is better" (listen/1224/).
- For puhuja: as it is.

### 2026-12-24: faster, the same samples (from puhuja's ef84fe5)
- Motivation: the owner: "bring speedup changes to pajupilli's puhuja". A sung part costs a render's time as speech does.
- Change: puhuja's commit ef84fe5 as it is. line.cc: the viscous and thermal losses (hfLoss, thermalLoss) without a branch, 16
  sections at once (an if around the stores had kept both loops at one section at a time); the walls' loss terms rebuilt only
  when a loss setting changes. string.h/.cc: the folds' masses, stiffnesses, damping and coupling in a table, rebuilt only when
  the tension, the mass, the coupling, the voice or the step changes. The sound is unchanged, speech and singing.
- Judged by: a line with words, p to ff, on this directory's sources with and without it: soprano, mezzo, countertenor, tenor,
  baritone, bass, the baritone in jazz and the mezzo in the Romantic style, and the choir: the files identical byte for byte. CPU
  time of a whole render of one singer: x 0.72 .. 0.76 (one pair each). 14 singer and choir groups of tools/test.py: the same
  results as without it (singer_never_vibrato, singer_ranges and finnic_singing fail with and without it, with the same figures).
- For puhuja: there already.

### 2026-12-25: a sung phrase keeps its full tone to the end (from puhuja's a191f55)
- Motivation: the owner: "on singing there should be no creak -- the quality of the sound needs to remain until the end of the
  phrase in the best quality". Speech lets a phrase end with breath, a lower pressure and (in puhuja since 4d12944, not here) a
  little creak. The singer was spared them only because its closing rest sets the word number to 0 (setWord(0)).
- Change: puhuja.cc, puhuja.h: Synth::sungPhrase_, true where the last vowel is a sung note (Shape::sungAt with a pitch and an
  end pitch): no easing of the pressure (LINE_END_PRESS) and no phrase-end voice quality (CREAK_END_*). Speech: unchanged. An
  ending the singer wants is asked for in setExpression, as before.
- Judged by: two phrases of an Ave Maria's words, soprano and baritone: the notes the same until the rest, the level within
  0.02 dB over the last 400 ms of the first phrases and 0.1 dB of the second (at most 0.5 dB anywhere within 35 dB of the
  loudest): nothing to hear; it is a safeguard. In puhuja, notes without the word number 0 lost 5.5 dB at their end without it.
- For puhuja: there already.

### 2026-12-29: brought up to date with puhuja's main 4bb4bc0; the singers' folds and jitter kept
- Motivation: the owner: "could you port the puhuja improvements to pajupilli". Upstream's speech work of 2026-12-24 to 29 under the singers and the
  band's calls: no clicks in v, w, nasals, around stops and in long vowels (the closure pocket, the seal, the tract's length and the side
  branch glide), a nasal passage of 10.5 cm, clearer k g ŋ d t l ɹ z and stops after a pause, one schwa that follows its neighbours, vowels that keep
  their shape until the lips close, the mouth opened in time, phrase ends that fade out (speech), learned sound lengths, melody and
  loudness of syllables (speech), text and numbers read as they are said. New files: finnish_numbers.h, sound_length_model.inc,
  syllable_melody_model.inc, syllable_loudness_model.inc.
- Change: merged three ways from e72daa0; conflicts in two comments only. All files are upstream's but for these, kept different:
  1. as before: line.h's nose seed; english.cc/.h's phrase draws by Rng.
  2. the folds of upstream's 4bb4bc0 (last night's): STRING_KAPPA 0.4002035 (there 0.6), STRING_ROUND 0.00012336226 (0.00006), STRING_KV_SHEAR 0.02
     (0.05), LARYNX_SRC_GAIN_DB 0 (-4.4), LINE_ASP_VOICED 1.0365374 (0.6246), LINE_ASP_VOICED_F 0.1392711 (0.0839). Its code is here.
  3. LARYNX_CYCLE_JITTER 0.00636 and LARYNX_CYCLE_SHIMMER 0.028042146 (there 0.002 and 0.008 since c9e3bf4): the singers take a quarter of them
     already (PJ_SINGER_JITTER_X, PJ_SINGER_SHIMMER_X; "the stepping is gone"), and would have had the cut twice.
- Judged by: tools/singertone.py on one line with words, p then f, eight voices. With upstream's folds: 2-4 dB more ring and 3-4 dB more at 5-10 kHz, but
  less steady on the tables practised with the old ones (the mezzo's wander 45 -> 150 cents, the tenor's 152 -> 237, the profondo's notes under 10 dB of
  harmonics to noise 2 -> 9). With the old folds: as before the merge or a little cleaner. A baritone's forte C4 goes off pitch at three of four
  tempos, before and after. 24 singer, choir and lyrics groups of tools/test.py: 273 checks, none fails. The band's 28 calls: the same lengths and
  beats, the level within 1.4 dB (measured with upstream's jitter and shimmer). Not yet heard.
- For puhuja: nothing new. To take its folds here, practise the singers' tables again on them.

### 2026-12-29: brought up to date with puhuja's main 54d4cd2
- Motivation: the owner: "integrate improvements of puhuja into pajupilli". Upstream's ten commits after 4bb4bc0: clearer vowels (ɛ in both
  voices: LINE_EH_MIX_IH 0.15, LINE_EH_DXC 0.05; hers ɜ LINE_ER_F_APH 0.65, ɔ LINE_AO_APH 0.5, ɑ LINE_AA_MIX_A 0.45; his æ LINE_AE_APH 1.3,
  LINE_AE_DXC 0.05) and consonants (the t and ɹ of "train", ɹ inside words, her k and tapped d, the k of "crane", the long l of "trouble").
- Change: english.cc, line.cc, puhuja.cc, puhuja.h, tuned_defaults.h, merged three ways from 4bb4bc0 without a conflict; every value is
  upstream's. Kept different as in the entry before: the folds, LARYNX_CYCLE_JITTER and _SHIMMER, line.h's nose seed, the phrase draws by Rng.
  LINE_PIRIFORM_AT 2.4 (1.5) is speech's: a singer with a trained throat has them at its tube's top (setSingTract, 2026-12-13).
- Judged by: 37 singer, choir and lyrics groups of tools/test.py: 370 checks, none fails. tools/singertone.py on one line with words, p then f,
  eight voices: pitch, wander and harmonics to noise as before, but for the baritone's C4, unstable before and after (the entry before).
  Two lines full of the changed vowels, soprano and baritone: each note's pitch within 3 c of before, no new clicks; her "girl" and "bird" 1-2 dB
  more at 0.5-2 kHz. The singers' practised tables were learned before it. Not yet heard.
- For puhuja: there already.

### 2026-12-30: puhuja's new folds for the singers, all their tables practised again
- Motivation: the owner on a soprano's line, old folds against upstream's new ones: "new folds much much better".
- Change: STRING_KAPPA 0.6 (0.4002035), STRING_ROUND 0.00006 (0.00012336226; the singers do not hear it), STRING_KV_SHEAR 0.05 (0.02),
  LARYNX_SRC_GAIN_DB -4.4 (0), LINE_ASP_VOICED 0.6246 (1.0365374), LINE_ASP_VOICED_F 0.0839 (0.1392711): upstream's, so string.cc and puhuja.cc are
  upstream's 54d4cd2 again. Still kept different: LARYNX_CYCLE_JITTER and _SHIMMER, line.h's nose seed, the phrase draws by Rng.
  Outside this directory: the tenor and the countertenor sing at a drive (setFoldDrive, in place of STRING_KAPPA) of 0.48,
  PJ_SINGER_DRIVE_HIGHMAN (src/jazzsinger.cc): at 0.6 the countertenor's E5 cracked (clean from 0.4 to 0.55) and the tenor's mixed A4 closed as
  long as his thick fold (0.373 of the cycle against 0.399; 0.337 at 0.48). Practised again on these folds and 54d4cd2's vowels:
  src/singer_data.h, singerformant_data.h, singerdyn_data.h, singervowel_data.h, singerintone_data.h, in this order (the intonation last: practised
  before the formants, it was off by up to 23 cents).
- Judged by: the owner, mezzo and baritone, old folds against new: "much better". Pitch with the ear off, nine voices, nine cells in ten within: soprano
  1.0, mezzo 0.6, contralto 0.5, coloratura 0.6, countertenor 0.7, tenor 0.8, baritone 1.7, bass 1.4, profondo 2.3 cents; single cells, most at the
  least pressure that sounds, miss by far more (a semitone or more in the soprano, contralto, coloratura, mezzo and countertenor).
  tools/singertone.py, eight voices: 2-6 dB more ring, 3-5 dB more at 5-10 kHz. Its harmonics to noise fall with the brightness alone; measured
  under 1500 Hz they are 26.1 dB against 26.8. Some soft "ee" notes of the mezzo and the contralto from D4 to F#4 start or drift off pitch, before and
  after. The band's 28 calls: the same lengths and beats, the level within 1.9 dB, the same on average.
  40 singer, choir, lyrics and band groups of tools/test.py: 366 checks, none fails.
- For puhuja: there already; its speaker keeps one drive for all voices.

### 2026-12-31: a first breath given is heard
- Motivation: every phrase a singer sings is a Synth of its own, so its breath is an utterance's first, which LINE_INHALE_FIRST (0) mutes: no sung breath
  was heard. The owner, a mezzo with it and without: with it "better"; then a baritone too, "ok" (2026-12-31).
- Change: puhuja.cc, the mute only where no first breath was given (setFirstBreath, the singers'). Speech, which gives none: as before, bit for bit.
- Judged by: eight voices, the breath before a soft phrase 22-38 dB under its first vowel (nothing before). tools/test.py singer_consonants.
- For puhuja: harmless there; nothing calls setFirstBreath.

### 2027-01-01: brought up to date with puhuja's main 05bee80
- Motivation: the owner: "bring latest ~/puhuja changes in pajupilli". Upstream's 99 commits after 54d4cd2. What can reach a singer: one throat for
  every vowel, with a second piriform fossa and the valleculae, and the vowels fitted again in it (41c8ad7); the folds feel the pressures without the
  source's shelves (LARYNX_SRC_SHELF_BACK 1); a new nose that closes sooner (ddd30dd, 3d9e096, e2b77ab); the breath follows the folds' own opening
  (338ce6c); the rolled r a mass on a spring (c3dfb6f); close e, o, ö in German, Italian and French (c15ecef, 2ae22b9), German's short vowels
  (d78abca); a consonant's hiss as a force outside English (531d3d2). The rest: English consonants and word ends, most of them in spoken sentences.
- Change: block.cc, english.cc, grid.cc, lang_zh.cc, langreader.cc, larynx.cc/.h, line.cc/.h, params.h, prosody.cc, puhuja.cc/.h, string.cc/.h,
  tuned_defaults.h, merged three ways from 54d4cd2 without a conflict; every value is upstream's. Upstream's uncommitted work (puhuja.cc) was not taken.
  Kept different as before: LARYNX_CYCLE_JITTER and _SHIMMER, line.h's nose seed, the phrase draws by Rng, a given first breath heard.
- Judged by: it builds. Taken before the singers were measured or heard with it (the owner: "I'm willing to risk it"). Their practised tables
  (src/singer_data.h and the others of 2026-12-30) were learned on 54d4cd2's throat and vowels.
- For puhuja: there already.

### 2027-01-01: the English sounds for those who sing and shout English; the French e and o only in French
- Motivation: two faults after the move to 05bee80. setAspiration now turns the English sounds off, and only puhuja's own English reader turns them on
  again: the English singers, the band's calls and Swing's shouters had lost them. And the French settings, which pajupilli borrows for eight more
  families of languages, now raise e, o and ø as French has them (2ae22b9): Spanish "fe" went toward "fi", "no" toward "nu".
- Change: puhuja.h, setSungPhrase(true): every phrase of this Synth is sung (sungAlways_); puhuja.cc, sungPhrase_ then stays on. puhuja learns from
  each vowel whether a phrase is sung, so an English phrase's first consonants, and those after a vowel without a note of its own, would be the
  spoken ones. Speech, which does not call it: as before. Outside this directory: setEnglish(true) and setSungPhrase(true) in src/jazzsinger.cc for
  English words and for a bare vowel, setEnglish(true) in src/bandwords.cc and swing/crier.cc; the readings cleared after the French settings, for the
  voice and for the reader of the words, in src/lyrics_arabic.cc, _bantu, _hindi, _iberian, _ja, _russian, _westafrican and _zh.
- Judged by: a mezzo's line with the fixes and without, by language: German, Latin, Italian and Wolof the same to the sample, Spanish too in words
  without e and o; English and the Spanish e and o differ. The band's 28 calls: the same lengths and beats as on 54d4cd2, the level within 3.3 dB. Swing's 62 sayings:
  swing/crier_test.cc, none fails. 38 singer, choir, lyrics and band groups of
  tools/test.py: 292 checks; one fails, as it did before this change: lead_singer, soft against loud (3.0 dB, at least 4 wanted). The singers' practised tables are still those of 2026-12-30.
- For puhuja: setSungPhrase as it is.

## The form of an entry

    ### YYYY-MM-DD: a short title
    - Motivation: what the lead singer (or another use here) needed, and why speech did not.
    - Change: files, functions, knobs; the default behaviour for speech (unchanged, or how not).
    - Judged by: the measurement or the listening that settled it.
    - For puhuja: how it would go in natively (a knob, an API call, a mode), if not as it is.
