# Bow strokes by era: what the director asks for (`kCueStrokes`, `PJ_DIRECTOR_STROKES`)

The owner, 2026-12-07: "can the director study when to ask for different ways to play, which ones are default or very
common, which ones are suitable for baroque etc." The strokes themselves: research/bow_landing.md.

Written from the performance-practice literature as generally taught (Boyden, *The History of Violin Playing from its
Origins to 1761*; Leopold Mozart's *Violinschule* 1756; Galamian, *Principles of Violin Playing and Teaching*; Flesch,
*The Art of Violin Playing*; Stowell, *Violin Technique and Performance Practice in the Late Eighteenth and Early
Nineteenth Centuries*). Not fetched or quoted here: the shares below are judgments from them, to be refined by ear.

## The bows decide much

- **Before ~1785 (the Baroque bow):** convex or straight stick, lighter at the tip, the hair's tension lower, the head
  narrow. Each stroke naturally swells a little and decays (the "small messa di voce" of a note); detached strokes
  are articulated by the bow's own lightness at the start (lancé-like), not hammered. The weak tip makes the long
  even legato and the heavy martelé of later music unnatural. Off-the-string strokes existed in a light form (a
  bounced stroke near the balance) but the sautillé and the ricochet as virtuoso strokes belong to the Tourte bow.
- **The transition bows (~1750-1790, "Cramer" bow):** more weight at the tip, a hatchet head: the strokes of Haydn,
  Mozart, early Beethoven: crisper detached strokes, the first martelé, the portato under slurs with dots.
- **The Tourte bow (from ~1785, standard by 1800):** concave camber, weighted, the ferrule spreading the hair flat: an
  even sustained tone from frog to tip, the martelé (Viotti's school), the spiccato and sautillé, the ricochet, the
  coup de talon at the frog.

## Stroke by stroke

| stroke | Baroque | Classical | Romantic | notes |
|---|---|---|---|---|
| détaché (plain) | default | default | default (with legato) | the player's own stroke; no switch |
| détaché lancé | very common (the default detached) | common | occasional | a stroke that swells and lets go: the Baroque bow's nature |
| porté | rare | common (portato under slurs) | very common in cantabile | the weight leaned in, expressive |
| hooked / slurred staccato | very common (dotted rhythms, French overture: the "hooked" bow, Lully's *règle du coup d'archet*) | common | common in virtuoso up-bow staccato | |
| Viotti bowing | absent (after Viotti, ~1780s) | common (Viotti, Kreutzer, Rode) | occasional | the syncopated accent in a slur |
| ricochet / jeté | absent | rare | common (Paganini, Mendelssohn, Saint-Saëns) | needs the Tourte bow's camber |
| coup de talon | absent | occasional (ff chords) | common (Brahms, Tchaikovsky ff chords) | the frog's weight |
| gettato | absent | rare | occasional | thrown at the frog |
| fingered tremolo | trills always fingered; measured tremolo rare | common | common (orchestral) | physics: a trill is one |
| bariolage | very common (Bach's Preludio in E, the cello suites' Preludes, Vivaldi) | common | occasional | open strings ringing |
| martelé / collé / fouetté | rare (the "coup d'archet" accent only) | common | very common | the bites (PJ_BOW_BITE, on since 2026-12-07) |
| spiccato / sautillé | rare and light | common from late Mozart / Beethoven | very common | the drawn bounce (PJ_SPICCATO_DRAWN, on since 2026-12-07) |
| col legno | rare (Biber's *Battalia*) | rare | occasional (Berlioz) | the composer's mark: CC 81, never the director's |

## The table (share of phrases whose bowing may use the stroke)

`src/director.cc`, by `Direction::style` (and jazz or a band):

```
                  lance porte hooked Viotti ricochet talon gettato fing.trem bariolage bite spiccato
Baroque            0.90  0.15  0.90    0      0        0     0       1        0.90     0.25  0.15
Classical          0.70  0.45  0.70   0.50   0.15     0.25  0.10     1        0.60     0.60  0.50
Romantic           0.45  0.80  0.50   0.35   0.60     0.75  0.45     1        0.50     0.75  0.85
jazz, a band       0.50  0.60  0.40   0.10   0.20     0.40  0.20     1        0.40     0.50  0.50
```

One draw per phrase and part (`Stream::kDirectorBowStrokes`, by the channel and the phrase): a bowing is marked for
a passage, not note by note, and a section's players share the cue, so they bow alike. The player's rules then find
where each allowed stroke fits (`BowPlayer::strike`, `start`): a dotted rhythm hooked, a fast group thrown, a hard
accented chord at the frog, a melody's long note porté, a short detached one lancé. Without a director (live keys,
-seq) every stroke is the player's own.

## Counted (2026-12-07, the seven on)

Stroke-path keys logged (the slurred notes not counted, but Viotti, fingered tremolo, bariolage and rebounds):

- Cello Suite 1 Prelude (Baroque): 151 plain, 8 hooked, 3 lancé, 3 bariolage, 2 fingered tremolo, 2 porté.
- Sarabande (Baroque): 137 plain, 6 fingered tremolo (its trills).
- Gigue (Baroque): 125 plain, 32 lancé, 4 hooked.
- The quartet (Classical): 288 plain, 19 hooked, 10 porté, 9 lancé, 7 fingered tremolo, 2 ricochet throws.

Before the palette, all seven allowed everywhere: the quartet's 351 strokes had 98 coups de talon and the Prelude's
16ths 64 hooked; both rules were tightened too (bow_landing.md).

## Open

- The shares are judgments: refine by ear and by piece.
- Style subdivisions: French versus Italian Baroque (the French hooked dotted rhythms and the *coup d'archet* far more),
  early versus late Romantic, folk fiddling (shuffle bowings, chops: not built).
- The bites and the drawn spiccato: heard "consistently better and more interesting" (2026-12-07), on; their counts
  in the pieces not yet logged.

## Slurs in a bowed Baroque solo (2026-12-07)

The owner: "too much is played as a slur on the same string instead of separate notes, leading to funny overall voice".
Counted (PJ_JOIN_LOG=1, each key's join): the Prelude 298 of its 467 keys slurred (200 on the same string, the left
hand alone), the Gigue 60, the quartet 84 of 405. The slurs were the plan's (kCueJoin, src/joins.cc kBaroqueBow: a
new bow on the beat, every quick note after it in the same bow): the key overlap followed the plan, only 4 against it.

Now (JoinNote::bowPattern, PJ_BAROQUE_SLURS 1): a bowed Baroque solo's phrase bows its beats' quick notes one way,
drawn per phrase (Stream::kDirectorBowSlurs 233, by the channel and the phrase): in pairs 0.4, each its own 0.25, three
and one 0.15, the beat's in one bow 0.2, as a cellist varies it passage by passage. The Prelude: 148 slurred, 284
separate (was 303 / 129); the Gigue 51 (was 61). Heard pairs: listen/1207 cello_bwv1007-1_slurs_old/new,
cello_bwv1007-6_slurs_old/new.
