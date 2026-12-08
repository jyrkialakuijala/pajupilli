# Blues, gospel and soul singing (2026-12-08)

What the lead singer's blues, gospel and soul manner (src/sing_soul.cc/.h) was built on. The sources are given from
memory, not re-read for this note; where a number is the build's own choice it says so.

## Blue notes are regions and movements, not pitches

- The "blue third" is not the tempered minor third. Titon's transcriptions of the downhome blues of the 1920s (Jeff
  Todd Titon, *Early Downhome Blues*, 1977) mark the third, the seventh and (less often) the fifth as "complexes":
  a singer moves inside the region between the minor and the major third and seldom rests at either end. The
  measurements published since (Court Cutting, "Microtonal Analysis of 'Blue Notes' and the Blues Scale", Empirical
  Musicology Review 13, 2018) find the sung third clustered around the neutral third, roughly 30 to 50 cents above
  the tempered minor third, most often approached from below; the seventh somewhat under the tempered minor
  seventh; the "blue fifth" hardly ever a held pitch, mostly a glide between the fourth and the fifth.
- Kubik (Gerhard Kubik, *Africa and the Blues*, 1999) derives the low seventh from the seventh partial (7/4 =
  969 cents, 31 cents under the tempered minor seventh) of West central Sudanic tunings, and the blue third from the
  meeting of two such partials-based scales a fourth apart. For the build what matters is where the pitches lie: the
  seventh towards 7/4 over the chord it is the seventh of, the third neutral over a major or dominant chord.
- Weisethaunet ("Is there such a thing as the 'blue note'?", Popular Music 20, 2001) argues that blue notes are not
  scale degrees at all but a way of playing against the harmony: the same sung pitch is "blue" over one chord and
  plain over the next. That is how the build decides: by the chord the singer hears under the note (the other
  parts' notes), not by the key signature. The key's flat third over the IV chord is that chord's seventh and is
  sung low; the key's flat seventh over the V chord is that chord's minor third and is pushed up.
- The classic gesture of the major third over a dominant chord is the bend into it from the minor third's side
  ("b3 into 3", as the project's bass and guitars already play it).

Built: neutral third 40 cents above the tempered minor third (PJ_SINGER_BLUE_THIRD_C), begun 15 cents under the
minor third and pushed up over the first 0.1 to 0.3 s; seventh 31 cents low (PJ_SINGER_BLUE_SEVENTH_C; half of it
over a plain triad outside the blues); flat fifth a slide of 45 cents through the note towards the note it goes to.

## Runs (melisma, riffs)

- Gospel and its children (soul, R&B) ornament a long note or a phrase's end with a quick pentatonic figure; the
  figure is "rhythmically inside": it ends on a chord tone on a beat. Legg's taxonomy (Andrew Legg, "A taxonomy of
  musical gesture in African American gospel music", Popular Music 29, 2010) lists the gospel singer's gestures:
  the slide, the glide, the scoop, the fall, the wail, the moan, the gospel vibrato and the gospel run or riff,
  with the run a "passing" figure, mostly descending, in the major or minor pentatonic with blue inflections.
- Speed: a practised gospel or R&B singer's runs are at about 10 to 14 notes a second at full speed; blues singers'
  melismas are shorter (three or four notes) and slower (6 to 8 a second) and stay in the minor pentatonic.
- Intensification: runs are rare in a first verse and become more frequent and longer as the song goes on; a vamp's
  repeated words are the place where each repeat is varied further (Horace Boyer, *The Golden Age of Gospel*, 1995;
  Pearl Williams-Jones, "Afro-American Gospel Music: A Crystallization of the Black Aesthetic", Ethnomusicology 19,
  1975).
- Each tone of a run is articulated by a small pulse of the breath or the larynx, not slid through; the vibrato
  stops for the run and comes back on the landing note.
- The "flip": one quick upper neighbour and back, in the middle or at the end of a note.

Built: figures in scale steps landing on the written note on a beat ("2 1 6 | 1", "3 2 1 6 | 1", "2 3 2 1 6 | 1",
"3 5 3 2 1 6 | 1", "5 3 2 1 2 1 6 | 1" ...), or filling the way into the next note; rates 10 to 14 (gospel), 10 to
12 (soul), 7 to 8 (blues) a second; the chance growing through the song and with each repeat of a phrase's words.

## Delivery

- Scoops and falls: accented notes are entered from below (a semitone or more, 90 to 160 ms), short phrase-end
  notes are let fall. A Lied singer does neither.
- Vibrato: the blues singer sings straight and puts a vibrato on the end of a phrase's last note; the soul singer
  holds a note straight and lets a wide, slowish vibrato in at its end; the gospel singer has a quick narrow
  shimmer (around 6.5 to 7 Hz) and a wide slow one for the climaxes (SingerDesign.md 3.6's table has 4.5 Hz and up
  to 150 cents for that one: not built here).
- Time: the blues line starts after the beat and leaves the second half of each four bars to the instrument's
  answer (the AAB verse: two bars sung, two answered). Soul and gospel leads lie back less; a choir does not.
- The breath is part of the rhythm: a quick, heard intake before a big phrase.
- Squalls, shouts, growls: at a climax the gospel singer goes to the top of the range with a pressed, bright and
  often rough tone. The roughness is the false folds' (SingerDesign.md 12 row 7); the voice model has none, so the
  build gives the level and brightness peak only.
- Low quick notes are often half spoken.
- Moans and hums on m and n: not built (a score's "mm" is read by the English reader as a word).

## The gospel choir

- Call and response: the lead free and ornamented, the choir answering in three-part close harmony (soprano,
  alto, tenor; a bass line is the quartet tradition's), straight tone, the words together, strong accents on the
  backbeat (the claps' 2 and 4), a vamp's repeats rising in level (Boyer; Mellonee Burnim, "The Black Gospel Music
  Tradition: Symbol of Ethnicity", 1985).

Built: with three or more singers the first sung part is the lead (PJ_SOUL_LEAD), the others the response: no
lay-back, no ornaments, no vibrato but a trace on the last chord, velocity +14 on beats 2 and 4, +5 for each repeat
of a phrase's words (up to three).

## How a piece is recognised

English words, and one of: the title's words ("blues", "gospel", "spiritual", "soul", a few well-known titles); the
twelve-bar form in the accompaniment's chords (I I I I, IV IV I I, V IV I I; ten bars of twelve); two or more blues
words over dominant seventh chords; two or more gospel words on a pentatonic tune. Soul is hard to tell from a
score: only by the title or the knob. PJ_SINGER_MANNER=blues|gospel|soul|none.
