# The cello's playing by era: what is built, what is not

The owner pasted five descriptions of cello playing on 2026-12-06 (Baroque, Classical, Romantic, the modern
orchestra, contemporary solo), after "cello should have more lines of continuity and much better phrasing" on the
first suite's Prelude (BWV 1007, Mutopia's public-domain MIDI, `~/midi/bwv1007.mid`; `bwv1007-1..6.mid` are the
Allemande .. Gigue). Their points, each against the code. The director reads the era from the notes
(`src/director.cc`: Baroque, Classical, Romantic; `-style` forces it).

## The bow's three (all eras)

- Contact point by loudness, scaled to the stopped length: built (`src/bassinst.cc`, beta x length / harmonic;
  the line's level moves it, `PJ_LINE_BOWPLACE`). The violin's fuller reach (`BassSpec::bowReach`, sul tasto at pp,
  hair tilted) is not on the cello: its bow turns dipped (Violin.md 1); open.
- Speed and weight inside Schelleng's window: built (`Bass::bowForce`, the slip ear `slipEar`).
- Crescendo by speed first: built (`bowSwell`, 9 dB a unit of the line).
- Bow distribution over a long note (save bow, bloom at the climax): not built; the stroke's length is not modelled
  as a budget.

## Baroque (built 2026-12-06: `PJ_BAROQUE_BOW`, a bowed part alone in a Baroque piece)

- Down-bow on the strong beats: built (`src/bowing.cc`); the stroke's growth now read from the phrase's hairpin, not
  a broken chord's rise in level (that had taken 24 downbeats up-bow).
- Quick notes of a beat in one bow, string crossings slurred (bariolage): `JoinStyle::kBaroqueBow` (`src/joins.cc`).
  The Prelude: 177 strokes (was 461 for 656 notes).
- Separate strokes on the string to their ends (0.97 at a leap or before a strong beat, else 1; were 0.80 / 0.93):
  the "speech" left in small separations, the line kept.
- Decay within the slur (first note weighted, the rest tapering): +0.06, -0.04 a note to -0.12 (accent cue).
- Good and bad notes: the director's metric accents (all Baroque parts), as before.
- Agogic accents on arrivals: the harpsichord's rule, x0.6, the note before held on to the late one.
- Messa di voce on long notes: the volume lines' own long-note shape (style 5: 1.6 dB).
- Lean on dissonances, release resolutions: the director's `diss` / `resolves`, as before.
- Ornamental vibrato only: as before (Baroque: long notes only).
- Phrase: hairpin to each crest (0.08 .. 0.16, the piece's +0.04) in place of terraces (a solo has no texture to
  terrace); the line carried over a join in running notes, a cadence's quarter or longer still lifted.
- Rubato: the Classical player's (1.5 % push, 4 % lean), not the ensemble Baroque's 0.8 / 2.
- Open strings in first position: the string choice's costs favour them in running notes (`pickString`).
- Gut strings, no endpin, convex bow, held between the calves: not modelled (one cello). Relevant to the stage
  coupling: a Baroque cello has no endpin to couple through; its feet are the player's legs.

## Classical

- Periodic 4 + 8 bar phrasing, punctuation at cadences: the phrase search (`d.phrases`) and the breath at a
  phrase's end; the question/answer pairing is not read.
- Tapering 2-3 note slurs (sighs): the director's sighs are for winds (`speaks`); the bowed solo's slur decay is
  Baroque only. Open: give it to Classical bowed parts.
- Narrow, faster vibrato on long notes only: Classical vibrato "light, on the longer notes"; its rate not by era.
- Off-the-string brush strokes (spiccato) in fast Allegros: not built (the bow never leaves the string by plan).
- Clean, silent shifts: as now (the slur's shift 30 ms + 4 ms a semitone).
- Subito piano, sforzandi: from the file's velocities only.

## Romantic

- Continuous cantabile, bow changes disguised: Romantic joins (long slurs), legato with a breath per phrase.
- Continuous varied vibrato: built (always, widest at the climax).
- Expressive portamento (beginning-note or end-note shifts on leaps): not built beyond the 30-70 ms slur glide;
  open, the largest missing piece for Romantic cello.
- High positions on lower strings for one colour: not built (the string choice prefers low positions); the
  vibrato's stopping of open strings is (`PJ_BOW_STOPOPEN`).
- Long-line bow distribution, peak in the bow's strongest part: not built.
- Rubato lingering on dissonances and peaks: built (Romantic 2.5 % / 6 %).

## Modern orchestra

- Unified section bowings, no slides, rhythm over rubato: the section's seats share the plan
  (`src/ensemble.cc`); the conductor's arc (orchestras).
- Extended techniques (sul ponticello extremes, overpressure, col legno, Bartok pizzicato, harmonics glissandi,
  quarter tones): harmonics and pizzicato exist; the rest not.

## Contemporary solo

- Scordatura (Kodaly's B and F#): not built (the cello's tuning fixed).
- Overpressure growl, subharmonics: the model can (raw Helmholtz with force past the window), not driven by a plan.
- Prepared strings, knocks on the top, tapping: not built.

## The great players (the owner's sixth paste)

- No neutral notes, each towards or away from a target: the phrase's hairpin to its crest, the dissonances leaned
  on; within a held note, the volume lines' long-note shape. Running notes have direction from the hairpin only.
- Core over surface: the slip ear keeps the force inside the window (`slipEar`); "listen to the room" not built.
- Contrast and extremes: the line's range is the style's (`kSize`); a fragile sul tasto pp needs the violin's reach
  on the cello (open, above).
- Vibrato as a palette (speed and width apart, delayed bloom): the delay and the climax width are built; speed and
  width by character are not.
- Shifts chosen invisible or vocal: invisible only (see Romantic).
- Breathe with the bow, the hall ringing in the silence: the lift at a phrase's end; in the Baroque bowed solo only
  at cadences (the owner asked for continuity first). How long a silence by the room's decay: not built.
- A point of view: the director's plan is one reading; a player's character (Casals, Fournier, du Pré) as a set of
  knobs: not built.

## Ornaments (built 2026-12-06: `PJ_ORNAMENTS`, on; the owner: "figure out how to do ornamentations")

Heard 2026-12-06 (the Sarabande and Menuet I, plain against ornamented; the Gigue's repetition colour off against on):
"the ornamented and repetition color samples 'after' sounded ok": both on by default.

The player's own graces, not written in the file, as they were not in the music (C. P. E. Bach's Versuch 1753, Quantz
1752, Tartini, Geminiani; Neumann's Ornamentation in Baroque and Post-Baroque Music). The director plans them
(`src/director.cc`, after the summary's other parts: `Direction::orns`, each the notes played in a note's place before
it and the tick its own note now begins at); the file player writes them in as notes slurred to it, each with a cue
from the note's (no vibrato, no phrase end; after the first, joined and a little lighter), and the note itself joined
to them and lighter: the resolution (`src/midifile.cc`, with the other cue work). Any melodic player plays them, as
they are notes; for now the tune (the melody's channel) and a bowed solo get them, Baroque and Classical.

- The cadential trill: the note falling a step onto a stronger beat whose note is as long or longer (an eighth at
  least), or onto a phrase's end: from the note above, its first quarter leaned on (the appui), then alternating
  6 .. 11 a second, quicker as it goes, at least four changes in a short note (never over 14 a second), the main note
  from the last change on (the point d'arret, a fifth of it at least). Chance 0.85.
- The appoggiatura: a long note on a beat (a quarter or longer, half a second or more) reached by a fall of a third to
  a fifth, or a phrase's last note reached from a step above: the note above for a third of it (half in a Classical
  slow movement). From a step below at a phrase's end: the port de voix. Chance 0.5.
- The mordent: a note on a beat, an eighth or longer, reached by a step up: main, below, main, ~1/14 s each. Baroque.
  Chance 0.3.
- The turn: a half or longer going on a step up, not a phrase's end: held for half or more, then above, main, below
  into the next. Baroque. Chance 0.3.

The neighbours are the pitches that sound round it within a beat (every part): a semitone or a tone, the harmony's;
none heard, a tone above, a semitone below. Never in running notes, chords or double stops, written trills, or a lower
voice of an implied two-voice line (a note more than 4 semitones under the bar's median). The chances x1.6 in a
section said again (its second pass), x0.5 in an echo, x1.3 in a slow piece (a quarter of 0.75 s or more), x0.5 in a
quick one (its trills kept); `Rng` by the channel (`Stream::kOrnament`). `PJ_ORNAMENT_LOG` prints each.

BWV 1007 with `PJ_ORNAMENTS=1`: Sarabande 1 cadential trill, 2 mordents; Menuet I 2 appoggiaturas (one a port de
voix), 4 mordents; Menuet II 3 + 4; Gigue 5 mordents; Allemande 1 mordent; the Prelude and Courante none (running
notes). Open: trills on long cadences with a turned ending (Nachschlag), the Classical trill from the main note, the
Romantic turn and portamento, slides (Schleifer), ornaments drawn in by the second pass of a repeat sign (the file's
repeats are written out, so the "said again" shade is what finds them), other instruments heard with them.

The same day's fix: a solo piece leaves its one player only when a sixth of its onsets or more (was a twentieth) are
voices no hand holds: the Sarabande went to three cellos at 5.2 % and back to one at 4.9 % when three ornaments
were added. Every movement of BWV 1007 is now one cello.

The repetition colour (`kCueColour`, `PJ_DIRECTOR_REPSHADE`) is now read by the bowed player: the contact point
x 2^(-colour/2) (towards the fingerboard in an echo, nearer the bridge in a rising sequence) and the pressure
+0.15 x colour, reached over ~0.15 s (`colour_`, `src/bassinst.cc`).
