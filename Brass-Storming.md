# Brass-Storming: 100 ideas to improve the brass

The ideas cover the trumpet, trombone, tuba, horn, muted trumpet and the brass section (`src/hornplayer.cc`,
`src/brasssect.cc`, `src/tube.cc`, the lip model, `src/slur_data.h`, the director). Where an idea comes from
something measured in the November 2026 brass debugging (level jumps, the section's first notes, velocity rows),
it says so. The ideas are unranked within each group. The last section picks a short list.

## A. Level stability and dynamics (the "arbitrary 10–20 dB" complaint)

1. **A level-stability test in `tools/test.py`.** Run `stab.py` in a reduced form: repeated, slurred and tongued
   probes at one velocity. Fail when the spread is over 3 dB or any note moves more than 6 dB inside itself.
2. **Measure the lip model's loudness against blowing pressure for every note.** Store the result as a
   2-D table (note × pressure → dB). The player then inverts the table to reach a target level, rather than
   assuming one slope for the whole instrument.
3. **Close the loop on the level.** The player listens to its own radiated RMS over about 50 ms and trims the
   pressure slowly, about 1 dB a beat. Real players do this; it would absorb regime flips.
4. **Detect regime jumps** (a period-doubling, or a jump to a neighbouring resonance) inside a held note. Pull
   the lip frequency back toward the aimed partial rather than letting the level jump 10 dB.
5. **Hysteresis maps.** Some notes have two stable amplitudes at the same pressure. Record which branch the
   attack lands on and always attack from the same side (pressure ramp from below).
6. **Make `windBreathShare` per note**, not per instrument. The slope is steeper in the low register of the
   trombone than in its high one.
7. **Re-measure the velocity rows after every change to the lip model.** Hook `velcurve.py -emit-winds` into the
   calibration step so that the rows never go stale silently.
8. **Fix the soft trombone notes**, which are still 4–7 dB too loud. Either the lip has a pressure floor, or
   `dynLo` clamps too high. Find which one before changing the table.
9. **Fix the section's v40 after a chord** (about 4 dB soft; the balance check wants 10–16 dB from v40 to 127,
   and it measures 21.5). Probably the shared `B.g` settles from the previous chord's seat count.
10. **Track the section's seat count by energy**, not just by whether a seat holds a note (`sounding`). A seat in
    its release still loads the shared gain.
11. **A dynamic limiter per player, modelled on the lungs.** Mouth pressure has a physiological ceiling, about
    25 kPa for the trumpet at fff. Clamp there instead of letting the director push past it.
12. **Smooth `dirGain` changes** to at least 80 ms, so a velocity-line step never shows up as a step in a held note.
13. **Split loudness from brightness in the director's line.** Today one number (lv) drives both. A brass
    crescendo should brighten more than it gets louder above mf.
14. **An "intended dB" log** (`PJ_BRASS_SHOW`) for each note: what the file asked for, what the director
    asked for, and what came out. Debugging would then read numbers rather than listen.
15. **A loudness reference by sones, not RMS.** Brightness at ff makes the trumpet sound louder than its RMS says.
    Calibrate the rows with the Bark measure we already have.

## B. Attacks and articulation

16. **Tongue types as a choice:** "t", "d", "l" and breath attacks, picked from note length, tempo and slur context.
17. **Double and triple tonguing** for fast repeated notes (`t-k`, `t-t-k`). The "k" attack is slightly softer and later.
18. **Fall-offs at phrase ends** (short and long falls), placed by the director in jazz when a long note ends a phrase.
19. **Doits:** an upward smear after short accented notes in swing.
20. **Scoops into long notes**: a bend from about 50–150 c below, more in jazz and in ballads.
21. **Shakes**: a lip trill between neighbouring partials, for the lead trumpet on sustained high notes in a big band.
22. **Rips and glissandi up to a target**, through the partials (valves half-down), when an interval over a sixth
    leads to an accent.
23. **Sforzando-piano** (`fp`) on long notes with a high velocity followed by a quiet bar.
24. **Ghosted notes in swing lines** (very soft, almost tongue-only), chosen from the velocity line's dips.
25. **Staccato length from the tempo.** Short brass notes should end with a tongue stop (an abrupt cut with a
    small pressure blip), not with the release ramp.
26. **Attack transients from measured data.** Fit the pressure rise times (5–30 ms) to recorded trumpet attacks
    at pp, mf and ff.
27. **Pre-attack noise**, a little air before the buzz, at soft dynamics only.
28. **"Cracked" (split) notes** as a rare event on very high, soft entries, with `Rng`. Turned off by default and
    allowed only in "live" readings.
29. **Accents on the second note of a slur** should come from pressure, not from the tongue.
30. **Marcato** (the "roof" accent): a hard tongue and a quick decay to about 60 %.

## C. Slurs, legato and the trombone slide

31. **Slur practice for every interval up to an octave.** Refill `slur_data.h` with more pairs per register.
32. **Lip slurs vs valve slurs.** Same fingering, a different partial: a smooth lip slur. Different valves: a short
    dip in the sound. Model the valve's half-open transit with the real bore.
33. **Trombone legato tongue ("d") on slide moves**, as players do, because a natural slide gliss is unwanted.
34. **A real slide glissando** for a marked gliss (pitch-bend data or a "gliss" verdict), including the break where
    the partial must change.
35. **Alternate slide positions** chosen to shorten slide moves in fast passages (4th for D, 5th vs 1st on the
    F-attachment, and so on).
36. **Slide vibrato** in ballads and Dixieland; the director picks it.
37. **Valve combinations that are sharp** (1+3, 1+2+3) corrected by the trigger or slide, as a pro would, or
    deliberately left sharp for a student reading.
38. **Air-pressure continuity across a slur.** The lips cannot change pressure instantly, so a slur up should
    carry a slight swell.
39. **Breath marks.** The player has a lung of about 4–6 L. It runs out on long phrases and the player must
    breathe. Take the breath where the music has a gap, and shorten the note before it.
40. **Pitch-bend data turned into lip bends** within ±1 semitone, and into slide moves for the trombone, rather
    than resampling.

## D. Tone, timbre and the bore

41. **Brassiness (nonlinear propagation)** made stronger at ff for the trumpet and trombone. Check that the
    shock-formation length is right for the real bore length at high pressure.
42. **A leadpipe on the trombone.** research/trombone.md lists it as missing.
43. **Mouthpiece choice per style.** A shallow cup for lead trumpet in a big band, a deep cup for the orchestra,
    and a flugelhorn-like cup in ballads.
44. **Bell vibration**, a slight colouring at ff (a lacquered or raw bell). Low priority, but audible on recordings.
45. **Fix the trumpet's tuning at ff** (v127 is −9.6 c), which fails the section's in-tune check. Players lip
    sharp notes down when they play loud.
46. **Lip-tension tracking with the ear**: the player hears the pitch and pulls toward the key within about 100 ms
    of the attack (`PJ_LIPEAR`). Check that this works at ff.
47. **Intonation tendencies per partial** (the 5th partial flat, the 6th sharp, and so on), and the player's
    compensations, including alternate fingerings.
48. **Breath noise in the sound** at pp, filtered by the bore.
49. **Spectral targets**: match the Fletcher and Tarnopolsky spectra at pp, mf and ff, as an automatic test.
50. **Horn (F/B♭ double horn) stopped and hand-horn tones:** the hand in the bell for pitch and colour.
51. **Horn "bells up"** at fff: brighter and louder, chosen by the director for climaxes.
52. **Tuba: valve air leaks and soft attacks.** The low end needs a slower attack (about 30–50 ms).
53. **Tuba pedal and "ghost" notes** for jazz tuba lines.
54. **Flugelhorn and cornet** as alternate bores for the trumpet channel, which the director picks (a flugelhorn
    for a ballad).
55. **Bass trombone** for the low parts of trombone channels (below E2), with triggers.

## E. Mutes

56. **More mutes for the muted trumpet:** cup, bucket and plunger alongside the Harmon. The director picks one
    from the style.
57. **Plunger "wah" from expression or modulation-wheel data**, and as a stylistic choice in swing (doo-wah on
    long notes).
58. **Harmon stem in or out**, a choice by era (Miles: stem out).
59. **Trombone mutes:** straight and cup in a big band, plunger for growl solos.
60. **Mute changes need time.** A player cannot mute and unmute within a bar, so the director plans mutes by section.
61. **Growl** (flutter tongue or singing into the horn) for plunger solos.

## F. The brass section

62. **Fix the tight-stab check:** seats within 10–30 ms and the lead never behind. The lead should lead by
    design, so offset the other seats from the lead's onset, not from the grid.
63. **Section vibrato agreement.** In a big band the lead uses a little vibrato and the section matches it. In a
    symphony the brass play almost none.
64. **Seat-specific tuning drift**, smaller than now: the seats' sd is 6.1 c, the target 2–5 c.
65. **Lead trumpet loudest by 1–3 dB** (`PJ_BRASS_LEAD_DB`), checked against the balance test.
66. **Voicing by the arranger's rules:** drop-2, spread and close voicings depending on register and tempo.
67. **The bari sax and bass trombone double the bottom** in big-band shouts.
68. **Section crescendos that land together.** The seats share the director's hairpin.
69. **Different section sizes from the file:** a Basie 4+4 or a small 2+1 front line.
70. **Stereo seating.** Trumpets in the back row, trombones in front, each seat panned and at its own distance.
71. **Section breaths together**, all seats at the same gaps.
72. **Saxes against brass call and response.** The director knows which section answers.
73. **Unison vs harmonised passages.** Detect unison lines and play them with tighter tuning and timing.
74. **The section listens to the drummer's set-ups** (kick and snare before a shout) and attacks with them.
75. **Release together.** The end of a long chord is cut together by the lead's gesture.

## G. Director and musical choices

76. **Brass-specific "verdicts":** big band, Dixieland, orchestral, Latin and soul horns, each with its own set of
    attack, vibrato and fall habits.
77. **Shape long notes** (the memory "long notes are shaped"): a swell over a busy band, a slight decrescendo
    over a quiet one.
78. **Phrase-level dynamics for solos.** Climb across the phrase, peak about two thirds through, and decrescendo.
79. **Swing timing per register.** High trumpet notes slightly late (laid back), low trombones on the beat.
80. **Ballad trumpet:** a darker mouthpiece, more vibrato, scoops and a softer tongue.
81. **Bebop trumpet:** light tongue, ghosted notes, fast slurs and little vibrato.
82. **Fanfare reading** for open fifths and fourths in triplet rhythms: hard tongue, no vibrato and ringing releases.
83. **Avoid "MIDI-ish" equal velocities.** When a file gives the same velocity everywhere, generate the phrasing
    from the melody's contour.
84. **Endurance.** After long high passages the lead plays a little softer and darker, like a tired lip.
85. **Range realism.** Fold notes above a playable limit down an octave, or mark them to be played as a
    screamer (a special attack).

## H. Room, radiation and mixing

86. **Directivity at high frequencies.** The trumpet beams above about 2 kHz, so the room hears a darker
    trumpet than the front mic does. Check how this interacts with the bell beaming already in `hornplayer.cc`.
87. **Bell up and down movement** (the memory "winds move in the room") linked to the phrase. Trumpets lift
    their bells on climaxes.
88. **Early reflections from the music stand** for section players (a stand-reflected bounce of about 1–2 ms).
89. **Distance compression.** Back-row trumpets lose highs through the saxes in front.
90. **Room feedback safety.** The earlier blow-up (a 7659 peak) showed that the gain can loop. Add a brass-level
    guard before the room.

## I. Tools, tests and calibration

91. **A brass "audition" suite:** ten short reference phrases (a jazz solo, a big-band shout, a chorale, a
    fanfare, a ballad) rendered after every change for listening A/B.
92. **Level regression per instrument** in the test suite: v40, v80 and v127 levels against the GM curve, ±2 dB.
93. **Pitch regression:** the cents of every note at pp, mf and ff for every brass instrument.
94. **An attack-time regression:** rise time to −3 dB per dynamic.
95. **A visual note-envelope dump**, a per-note dB-over-time plot so that a level jump inside a note is
    obvious at a glance.
96. **A fuzz test of the lip model** with random pressure ramps. Watch for NaNs, blow-ups and stuck regimes.
97. **Compare against recordings,** not only the SoundFont, for spectra at ff. (The user's listening outranks
    SoundFont metrics.)
98. **One calibration file for all brass** (dynamics, velocity rows, levels and tuning), regenerated by one
    command.
99. **Speed:** profile `tube.cc` and the brass section. With six seats, each a waveguide with a nonlinear
    bore, the section may be the most expensive part; cache per-note tables.
100. **Document the brass player's decision chain** (file, director, player, lips, bore, room) in MANUAL.md, so
     that every knob is findable.

## Picks for next

The first to do, in this order:

- **45:** the trumpet's ff tuning, which fails the in-tune check now.
- **9:** the section's v40 after a chord, which fails the balance check.
- **8:** the soft trombone notes.
- **62:** the section stabs, which fail the tight-stab check.
- **2/3:** a level table and gentle self-listening, the root fix for "arbitrary levels".
- **18–20:** falls, doits and scoops, the largest jazz realism gain for the effort.
