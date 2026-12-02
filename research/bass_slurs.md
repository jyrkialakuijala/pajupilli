# The basses' slurs (2026-12-01)

Asked for: the left hand's slurs on the basses, "slur patterns in general used in bass groove", after the guitars' (jazz_guitar.md 13.2,
13.12). Built: `src/bassplan.cc` (`planBassSlurs`), with -play. The jazz and blues parts on the grid have their ornaments
from part 2 of `src/bassplan.h` (until 2026-12-02 `src/bassorn.h`; double_bass.md, "The bassist's left hand"), and there this plan does nothing; nor for a fretless in a jazz band's file.

| | double bass | finger | pick | fretless | slap |
|---|---|---|---|---|---|
| hammer-ons, pull-offs | 0.7, to 2 semitones | 0.9, to 4 | 0.55, to 3 | (slid) 0.9, to 4 | 0.8, to 3 |
| half steps | one finger slid, mostly | hammered, some slid | as finger | micro-slides | hammered |
| chromatic runs | a finger gliding, two after a stroke | three after a stroke | two | two | two |
| scoops | yes | 0.6 | 0.4 | its own | 0.5 |
| major third from the minor | | yes | | | yes |
| shifts in a walk (plucked, the finger under way) | yes | | | | |
| a skip slurred into the beat (a dead note made live) | yes | | | | |

(The skips are put in on the grid, where the ornaments have the part: so far this one hardly comes.)

- From off the beat into it 0.5, off-beats 0.28, sixteenths 0.42, into the bar's one 0.12; an accent a tenth of that; pairs, three in a row
  only in a run. Keys held over 1.35, gaps over a third of the interval none, softer than the last 1.4.
- A figure (place in the bar, two intervals, rhythm) is decided once: the groove's slurs come back each time; the fourth bar of four is its own.
- The time: a join is heard as the finger moves; its event is 0.55 of the move early, without the pull's and the bloom's advance.
- E2 and E3 on the upright are mostly plucked (the body near 165 Hz splits them, plucked too); on the electrics nothing joined over the
  G string's dead frets 5-7. A slower half step onto a beat on the upright is plucked: its string has lost 10 dB in a third of a second.
- The stroke carrying a join is dug in by 8 % (`PJ_BASS_SLUR_DIG`).

Measured (12 pairs, eighth into beat at 150, joined against plucked, the second against the first, medians): electric -3.5 dB, pick -0.5 .. -4,
fretless -3, slap -6, double bass slurs -5, slides -1 (E3 -12, E2 -8: the body). In tune within 4 c of plucked but at those two. A slide has no click (over
2.5 kHz under the pluck; the first version's was 8 dB over). `PJ_BASS_SLUR=0`: bit for bit as before (five basses).

Knobs: `PJ_BASS_SLUR` (all; 0: none), `_SLIDE`, `_SCOOP`, `_SHIFT`, `_SKIP`, `_TAP`, `_DIG`, `_DEBUG`; `PJ_EBASS_HAMMER`, `PJ_EBASS_PULL`, `PJ_BASS_SLIDE_TAP`.
The owner, 2026-12-01, of the listening pairs: "the slurs sound ok let's keep all".
