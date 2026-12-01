# The room of a rock, pop or electronic piece

The owner, 2026-12-01: "most electronic music/pop/rock should be mixed in studio or some ballads in small hall, slowest
ballads perhaps large hall". Built in `src/bandroom.*` (`-play`, only where no `-room` was given).
On the listening pairs, the same day: "yes, good choise -- we should always interpolate the spaces, for pop -- sometimes it may make sense
to put the lead singer to a 2x larger hall than the rest of the band".

Before: pop (the pop verdict, popmode.h) in the studio; rock and electronic music in the hall (2500 m3, 1.8 s), one with a timpani
part in the concert hall, with a church organ's in the church.

- **What counts.** The pop verdict's pieces. Electronic: synth programs 60 % of the notes, or 30 % with drums. A band: a beat
  (bass drum, snare or claps; a cross-stick beside amplifiers or synths) and an electric bass, an electric guitar, synths, a clavinet or
  an electric organ; or distorted guitars, or electric guitars and bass, without drums. Not a band: mostly
  orchestral instruments, an orchestra's percussion kit, an upright bass over the electric instruments. The jazz verdict rules it out unless the band
  has distorted or many electric guitars (rock and roll swings), or synths over an electric bass.
- **Order.** Arabic music and a string band keep their rooms. The timpani's and the organ's come after it.
- **The room.** The studio (150 m3, 0.5 s). A ballad: from 84 a minute down, towards the small hall (600 m3, 0.95 s) at 70, then
  towards the hall at 54; between them the geometric means, as jazz does. "The large hall" is read as the hall, not the concert hall.
- **The tempo felt** is the backbeat's, two beats apart (the firm strokes' median spacing), so a ballad written at 140 is one of 70.
  Under 0.45 or over 2.2 of the written tempo, or under 40, the written one is taken. Fast values can be double the truth (no effect: the studio).
- **Gentle, by degrees** (no jump between rooms): distorted guitars 4 .. 12 % of the notes, and 5 .. 8 drum strokes a second, take a slow
  piece's extra room away (half at `_DIST`, `_BUSY`): hip hop, half-time rock, a busy groove over a slow backbeat stay in the studio.
- **The lead singer** (`voice-lead` parts of these pieces): the band's room x 1 .. 2 in volume (`PJ_SINGER_ROOM` 2; 1: the band's). Whole
  under 84 a minute, none from 120; whole up to 2.5 notes a second, none from 5; none from 30 % distorted guitars (whole to 10 %). The decay
  follows the rooms' own law (volume to the 0.455th power, at most 2.2 s: x 1.37 for twice the volume); the microphones as far as keeps the
  direct sound's share. The owner, 2026-12-01, of the whole band with the singer's room doubled (*All the Man That I Need*): "is good".

345 files (random ones of the collection, and jazz files): 110 in the studio, 16 ballads in larger rooms (before the degrees of gentleness; since, *What's Up*, *Time* and others stand a little above the studio). Of the jazz folder's, one moved
(`desire.mid`, clean electric guitar, 4077 drum strokes). Missed: pop with none of these programs (a piano for every part, acoustic guitars alone),
"Superstition" (timpani part, brass), drumless songs.

Knobs: `PJ_BAND_ROOM` (1; 0: as before), `_SLOW` 84, `_SMALL` 70, `_HALL` 54, `_BUSY` 6.5, `_DIST` 0.08, `_DEBUG`.
`PJ_POP_ROOM=0` takes the pop verdict out of it.

Two switches at 150 m3 made to agree with it: the basses' small room grows from the booth to the studio between 150 and 600 m3 (it
jumped); the riff guitarist stays dry and close with the plate in a rock band's studio (the studio alone had taken that away), in a pop piece in the band's room, whatever its size.
