# Ideas and loose ends

Work noticed but not done, collected 2026-11-28. Open questions for the owner are in `TODO.md`.

## The double bass slap (research/double_bass.md §7g)

- **Live playing never slaps.** The slap is chosen from the score before the piece
  (`planBassSlaps`, src/bassinst.cc, wired in src/midifile.cc), so a keyboard player gets only the
  growl of a hard key (the air knob still turns the pull outward). The player could keep a sense
  of the bar from the notes it hears (their spacing, the strong beats) and choose a slap now and
  then by itself.
- **Other occasions.** A crash with the band at forte is one (built). Others a bassist might
  hear: a band hit (every part together, short, loud), a stop-time break, a drum fill's landing.
- **One metre for the whole piece.** The plan counts bars by the file's first time signature
  (`Song::barTicks`); in a piece that changes metre the 2-16 bars' wait is counted in the first
  metre's bars.
- **The bass player's own random numbers.** `BassPlayer::urand` (src/bassinst.h) is an inline
  LCG, against the rule to use `Rng` (src/rng.h). The new slap plan uses `Rng`. Moving the player
  over changes its pair variations and scoops a little: listen before and after.

## The last chord listened to (Director.md)

- **Stretched twice when the director acts.** The director's own tempo already slows into the
  last chord and holds it (x 1 + 0.3 + the ritardando's depth); the piano's and bells' hold
  (`PJ_FINAL_LISTEN`, src/midifile.cc) adds on top. 2.5 s more on the test phrase; check by ear on
  slow pieces.
- **Only the grand and the tubular bells, by their program.** The bright and upright pianos (and
  the electric grand, the celesta, the vibraphone: other ringing instruments) are left out. A part
  moved onto the grand with `-reinstrument` may be missed: the check uses `forProgram` of the
  file's program; not tested.

## The grand's wound bass hammers (research/piano.md §13)

- **Not recalibrated.** The level moved under 0.8 dB, so the piano's level tables were left alone.
- **The nap over the wound keys jumps** (× 1.25 deeper: −21 dB above 1.5 kHz at E2 v40, −0.4 at
  v115). The voicing there may want a look of its own.

## The swing (Hihat.md 3.3)

- **Where one curve by tempo fails** (the owner's list): sixteenth-note swing at slow tempi, hard
  shuffles near 3:1 at 130-160 bpm, double- and half-time feels, irregular pockets. Today every
  straight jazz file is swung on the eighths by the written tempo.

- **Stutters, hemiolas, stop-time muting and the cues for them** (the owner's notes): not built.
- **The gate still swings a march (blasmusi) and a few pop files**; the two-feel and a swing written
  without a walking bass are missed.

## The manual

- `MANUAL.md` says nothing yet of the slap as the bassist's choice, the last chord held, or the
  wound hammers softer (the research notes and Director.md do).

## Tests already failing (before 2026-11-28's changes; the same with them turned off)

- grand-piano: the pedal let go, the dampers land (−23.9 dB under the chord, the test wants 25-40).
- grand-piano: MIDI 21 at 127 rings brighter for its stretch (2-5 kHz +7.3 dB without the softer
  hammers, +10.7 with them).
- bright-piano: brighter than the grand (+7.2 dB median above 2 kHz).
- real-time margin (bright-piano); the grand's fails only under load.
- fretless: a bare third above, the bass leans in (+10.1 c).
- brass section (another session's src/brasssect.cc): the tuning, stab and velocity-range checks.
- woodwinds: the bottle's notes 82 and 83 silent.

## Tongued intervals (research/slurs.md §14)

- **The brass still scoop into a tongued interval:** 120-140 c at the 90th percentile (trumpet,
  horn, trombone, tuba, muted trumpet). Next: a number for the lips set for the new note before
  the tongue lets go, practised as the others are (tools/slurs.py `tongued`).
- **The tuba and the horn fail most** (89 and 18 intervals of 760 and 746 don't speak well).

## The bells' beams (research/held_motion.md)

- **The audience's share** of a beamed band's reverberation (0.8) is one number for every room;
  a church's or a studio's floor ahead isn't an audience.
- **The aiming itself** (sounding from its own places) changes the level a little against before,
  and the recorder's and flute's balance between notes; not recalibrated.
- **Not moved:** the brass section, the saxophones, the bassoon; the pan flute's tilt is in its
  own backlog.

## Waiting on the ear

- `listen/tongued-*-{without,with}-listen.wav`
- `research/gm_compare/work/panflute-long/solo-*-{beam,beamstill,still}.wav`
- `listen/bass-slap-{chosen,by-velocity}-listen.wav`
- `listen/lastchord-*-{held,written}-listen.wav`
- `listen/piano-wound-{softer,before}-listen.wav`
