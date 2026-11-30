# Sixteen pop beats

Test pieces for the pop drum set (`PopDrums.md`). Sixteen General MIDI files, drums alone on
channel 10, written by `tools/popbeats.py` (run it again after changing a pattern there).

Each file:

| Bars | What |
|---|---|
| 1 to 7 | the beat as a verse plays it (a crash on the first beat) |
| 8 | a fill |
| 9 to 15 | the beat as a chorus plays it (a crash on its first beat) |
| 16 | a fill |
| 17 | the closing stroke: bass drum and crash |

They are written as a machine would play them: on the grid, one velocity for each kind of stroke,
with only the ghost notes, a few accents and the swing of two beats written in. Making such a part
sound played is the pop player's work, and these are what it is tried on.

| File | Tempo | The beat | Era it stands for |
|---|---|---|---|
| `01_straight_eighths` | 100 | bass drum on 1 and 3, snare on 2 and 4, eighths on the hi-hat | any |
| `02_kick_on_the_and_of_two` | 112 | the commonest push: the bass drum on the "and" of 2 | 1970s on |
| `03_syncopated_kick` | 96 | a two-bar bass drum figure with the sixteenth before 3 | 1970s session playing |
| `04_sixteenth_hats_ghost_notes` | 88 | sixteenths on the hi-hat, ghost notes between the backbeats | 1970s soul and funk in pop |
| `05_disco_open_hats` | 120 | four on the floor, the hi-hat opened on every off-beat, a clap with the snare | 1974 on |
| `06_disco_sixteenths_clap` | 126 | four on the floor, sixteenths on the hi-hat, the clap alone on 2 and 4; a tambourine in the chorus | late 1970s |
| `07_half_time_shuffle` | 88 | triplets on the hi-hat, ghosted middle notes, the backbeat on 3; the ride in the chorus | late 1970s, early 1980s |
| `08_snare_on_all_four` | 128 | the snare on every beat, a tambourine accenting 2 and 4 | 1960s soul, and its revivals |
| `09_eighties_machine` | 118 | machine accents on sixteenth hats, a clap on the snare, a double clap every second bar, a cowbell in the chorus, falling toms | 1982 to 1988 |
| `10_power_ballad_half_time` | 66 | the snare alone on 3 in the verse; 2 and 4 on the ride in the chorus; a long tom fill | 1980s ballads |
| `11_new_jack_swing` | 104 | swung sixteenths (60 %), a busy bass drum, a clap on the snare | 1987 to 1993 |
| `12_nineties_natural` | 112 | eighths, a ghost note, the sixteenth before 3; the ride in the chorus | 1990s pop-rock |
| `13_late_nineties_tight` | 94 | a tight programmed beat, a clap on the snare, sixteenth hats in the chorus | 1997 to 2003 |
| `14_dance_pop_four_on_the_floor` | 128 | four on the floor, off-beat open hats, the clap alone; snare rolls into the chorus and the end | 2008 to 2013 |
| `15_three_three_two` | 100 | the 3 + 3 + 2 bass drum with a cross-stick and a shaker; in the chorus four on the floor under the snare's syncopated figure | 2015 to 2018 |
| `16_disco_revival` | 120 | four on the floor, tight eighths; in the chorus the opened hi-hat, a clap and a tambourine | 2020 on |

The patterns are generic ones of their kinds, not transcriptions of any record.

To hear one: `./pajupilli -play demo/pop_beats/05_disco_open_hats.mid -o disco.wav`
