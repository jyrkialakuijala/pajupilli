# The orchestra reviewed by a panel (2026-12-11)

The owner asked for the board of the Berlin Philharmonic, five members of different musical, cultural and scientific
backgrounds, to review every orchestral instrument, with topic experts, instrument builders, tuners, maintainers and
people born into each local musical culture. The panel below is invented, written in those roles; it names no real
member of any orchestra. It cannot listen: every finding rests on short dry renders at 48 kHz with one frozen binary
(the tree of 2026-12-11, other sessions' uncommitted work included), measured with numpy/scipy, and on the code and
notes (file:line). Published reference figures recalled from memory are marked "(to check)". The renders, test MIDI
files and analysis scripts were kept in the session's scratchpad (`review/<chapter>/`), not in the repository.

The panel:
1. a concertmaster violinist of the German school, the Romantic and Austro-German repertoire;
2. an oboist trained in Paris and Vienna, period-instrument practice;
3. a principal timpanist with a doctorate in musical acoustics;
4. a double bassist from Hungary, raised in village string bands;
5. a cellist born in Seoul, raised in New York: contemporary music, a recording studio's ear.

Each chapter brings its own guests (makers, a bow maker, reed makers, a cymbal smith, a bell founder, a piano and
celesta tuner, repairers, a Tonmeister, a librarian, players born into the Viennese, French and German traditions).

## Status of the corrections (paused 2026-12-15)

The correction work on this review ran from 2026-12-12 to 2026-12-15. It is paused at the owner's request. Every
change listed as done was heard by the owner as an A/B pair and approved. "Not done" means not taken up by this
correction work; other sessions may have touched some of these items since, so check the code before starting one.
Item numbers refer to each chapter's ranked list below.

**Done (heard and approved)**

- Round 1 (664211b, 9ce8c29; "all good as B"): orchestral string parts become sections (*The orchestra together*
  #1, across #2); the brass section louder at ff than at mf (*Brass* #1, in part: the seats' row was fitted on plain
  lips, see the open items); the horn's C#4 fingering (*Brass* #2, in part); a guessed tempo where the score has none,
  K. 458's Adagio (*Together* #2, in part); the Christmas Oratorio's timpani taken from the track names (*Together* #4,
  in part); round 2's shamisen low string, the Synth Voice's vowels and the 808 cowbell.
- Round 2 (664211b; "All B were better"): the bassoon's A4-B4 (*Oboe, English horn and bassoon* #3, in part); the
  English horn's F#5 start (*Oboe* #2, in part); the cello's E5 v120 whistle and G2 v80 start (*Cello* #2, in part);
  the horn's slurs re-practised through C#4 (*Brass* #2); the Haydn minuet's tempo (*Together* #2); a hymn's
  editor's note no longer sung; two seed collisions (kSectionHabits, kBowDoubleStops). The hand-made seeds of
  across #9 (horn.cc, timpani.h) go through `streamSeed`.
- Round 3 (1526701): the reeds' top notes voiced: saxophones to written F#6, oboe to F6, English horn to E6, clarinet
  altissimo to C7 (*Flute, piccolo and clarinet* #1; *Oboe* #3, in part; across #3, in part); the clarinet's prime
  at the sounding pitch; the saxophones' and English horn's starts (*Oboe* #2, in part); the contrabass's ff bow travel
  at G1/F1/E1; the cello's high starts, D5 and the C5-E5 lines (*Cello* #2).
- Round 4 (de089e2): the clarinet's C6 slurs and its keys 83-94 refitted (*Clarinet* #7-8, in part).
- The bowed strings' intonation (de089e2, dc35be7, 21ce24d, 9d64c8c): the violin family's left hand at the release
  (vibrato on, finger roll, bias); the player's ear trusting readings up to 50 c (the cello's loud D2 no longer 35 c
  sharp); the tension rise spread bridge to peg and the bridge's give (*Violin and viola* #1, in part); the cello's
  vibrato narrowed up the neck, E5 +-35 -> +-24 c (*Violin and viola* #2, for the cello); the ring after the bow on
  the note's pitch whatever the vibrato's phase; the violin's double stop's second listen; the violin's and viola's
  high notes tuned by the pitch as heard (the viola's E6 "+17 c" was the test's measuring; +2.5 c as heard).
- Not from the review, done alongside: the double reeds' "du" and du-gu double tongue (29a18ef, the owner's own
  playing notes, Baroque.md).

**Built and left off by ear**

- The violin's and viola's vibrato narrowed up the neck (`PJ_VIOLIN_VIB_POS`): "too narrow for my taste". Do not
  narrow it again without asking.

**Open: waiting for the owner's decision**

- The v120 bow swings the low strings 1.5-1.7 times a real ff, the rest of the forte pitch rise (7-10 c would remain
  with a real swing; narrowing costs 4-5 dB at ff). *Violin and viola* #1.
- Bow economy (`PJ_BOW_SAVE`) with arm weight (*Violin and viola* #4); sul G / sul D; staggered bowing.
- The brass section's lips: another session made the seats' lips not plain, and the velocity row approved in round 1
  was fitted on plain lips; it needs a refit if that default stays.

**Open: known faults found during the work, not yet fixed**

- Strings: the violin's C#7/D#7 and the viola's F6/G6 5-7 c flat with almost no vibrato; the contrabass's B2 read an
  octave off in the in-tune test and G1 lost at bow changes; the cello body's 442.6 Hz and 169 Hz modes ringing at
  their own pitch after the bow (the body is approved by ear); the "elastic bow stage 1" test; the violin's "louder
  is brighter" test at its limit.
- Reeds: the oboe's C6 cracks after Bb5 (no Bb5-C6 slur practised) and its F6 falls after a rest; the soprano sax's
  C5->C4 slurred at v90-100 and its F#6 not found; the English horn's F6 not found; the baritone's 17 tongued
  intervals and D#2 v30/v40 starts at 129 ms; the other saxes' bottom notes about +12 c in the bore; the bassoon's
  C5-E5 and E3 ff.

**Not done**

- *Across the chapters*: #1 dynamics by the instrument rather than a fader (flute, oboe, bassoon, horn and tuba past
  mf, tubular bells, glockenspiel, xylophone; `-play`'s high-median velocity scaling); #5 vibrato by school; #6 the
  score's words (rit, pizz., arco, sord.) and the vocal track names; #7 seating and concert pitch (443, 415); #8 the
  missing instruments (tam-tam, clash and suspended cymbals, concert snare, open bass drum, stopped horn, straight
  mute, Oehler and A clarinets, double horn, Viennese oboe and horn).
- *Violin and viola*: #3 the bow's drive above 7 kHz; #5 the vibrato's 10-14 dB tremolo; #6 the real viola as a
  choice; #7 the viola's Eb3 octave and the open E's balance; #8 the bow change's +20 c tail; #9 the top octave's
  bridge hill; #10 Bb6/B6 and Eb6-F6; #11 fingerings by phrase; #12 the bow's physics; #13 the fiddle's idioms.
- *Cello, double bass, harp and section*: #1 the section bass anti-phase in mono; #3 the contrabass's E/A family
  evenness (only the ff bow travel was done); #4 the hall's low colouring; #5 seating; #6 section sizes and ranges;
  #7 the contrabass's vibrato by style; #8 the cello's high long notes (partly helped by the intonation work, not
  re-measured against this item); #9 the cello's velocity steps; #10 the harp's bottom and ff; #11 section intonation.
- *Flute, piccolo and clarinet*: #2-6 and #9-13 (throat Bb, the flute's low spectrum, dynamics by breath, flute
  vibrato, ff whole notes, piccolo, Oehler clarinets, expressive intonation, `-scale`, extended techniques).
- *Oboe, English horn and bassoon*: #1 reed dynamics; #3 the bassoon's tenor F#4-E5 (only A4-B4 done); #4-11 (the
  bassoon's formant, vibrato by school, wide-leap slurs, bell lip and bulb, the bassoon's band, reed contact, duduk
  and shawm, period variants).
- *Brass*: #3-13 (horn and tuba ff, vibrato by school, stopped horn and mutes, the horn's low octave, the tuba's low
  entries, trombone glissando, low register and top, the horn's rip, German instruments, life in held notes).
- *Timpani, percussion and keyboards*: all of #1-12.
- *The orchestra together*: #3 seats on one stage; #4 the BWV/HWV style and vocal names (only the timpani name done);
  #5-12 (unisons equal, phrase-final tempo, concert pitch, a narrower hall, a shared time feel, relative dynamics,
  score details, a stalls seat).
- *Round 2* chapters (pianos, organs, free reeds, guitars, basses and the rest): only the three items named in round 1
  were taken up.

**Audit and implementation designs (2026-12-15, see `OrchestraReviewFixes.md`)**

- Code audit at `213a5fb` found several items listed under *Not done* above already implemented by other sessions:
  section bass mono high-pass (`PJ_ROOM_BASSMONO` / `PJ_ROOM_BASSMONO_LATE`, `src/room.cc`), denser hall network
  (`PJ_ROOM_DENSE`, 32 lines), clarinet throat Bb refit (`clarinet-row1211`, `src/gmkeys_data.h`), timpani (1,2)
  ka-dependent decay (`PJ_TIMP_12DECAY`, `src/timpani.cc`), timpani/cymbal `streamSeed` and comment hygiene,
  MusicXML exact-word `rit`/`calando`/`caesura` and tempo reading (`src/musicxml.cc`), track names and
  BWV/HWV/TWV/BuxWV/RV Baroque detection (`PJ_TRACK_NAMES`, `src/midifile.cc`, `src/director.cc`), and Round 2
  guitars, tango, harmonica, organ treble puff and harpsichord (`d07aecd`).
- Concrete, knob-gated implementation designs (with Python Hertz-contact ODE verifications for the bar instruments)
  are written up in `OrchestraReviewFixes.md` for: tubular-bell dynamic range (*Percussion* #2), glockenspiel 5.3x
  strike balance and glockenspiel/xylophone velocity brightness (#3), celesta box coupling and felt curve (#9),
  carillon nominal-led strike (#10), timpani drum windows and high-ka decay (#4), orchestral brass straight tone by
  style (*Brass* #4), trombone glissando position planner (*Brass* #8), unison/octave equality in `voicing.cc`
  (*Together* #5), and the remaining hand-composed seeds (*Round 2 Across* #8).

## Across the chapters: what the panel would fix first

1. **Dynamics as a fader, not as the instrument** (flute, oboe, bassoon; horn and tuba past mf; tubular bells 12 dB;
   glockenspiel and xylophone no brighter when harder). Trumpet and trombone show it can be done: G5 +31 dB and the
   centroid x3 from v20 to v127. Also: `-play` scales a file whose median velocity is over 96 (midifile.cc:1796), so
   v100/115/127 render alike.
2. **The orchestra's sections**: string parts named "Violin I .. Contrabass" in an orchestral file are one player each
   (director.cc:3141; Violin I 6.6 dB under one flute); the brass section (GM 62) gets softer at ff (-21.9 -> -28.0 dB);
   the GM 49 section basses are anti-phase left/right under 120 Hz (a mono sum loses ~9 dB).
3. **Notes outside the built compass folded an octave without warning**: the clarinet's altissimo above written C6,
   the bassoon's tenor register F#4-E5, the oboe from D6, horn notes under F2.
4. **Attacks and leaps that land off the note**: reed attacks start flat and snap in (EH F#5 ~140 ms near -390 c),
   the horn's D4/Eb4 at -166 c in quick tonguing, clarinet leaps staying on the twelfth, tuba entries +50..+83 c.
5. **Vibrato by school**: none on flutes and reeds unless the director places it, ±3 c when it does; the horn ±17 c
   and the trumpet ±18 c under the Romantic style, where German and Viennese brass play straight; the violin's width
   growing to ±42 c high on the low strings; the vibrato making a 10-14 dB tremolo on held violin notes.
6. **The score read**: no metronome mark -> 100 a minute (musicxml.cc:1036; 10 of 12 quartet movements); "rit"
   matched as a substring ("con spirito" slows); pizz./arco/sord. words ignored; the Christmas Oratorio's timpani as
   toms, solo voices on saxes, organ as rock organ.
7. **Seating and pitch**: every part at the centre (OrchestraConfiguration.md not built); A = 440 only, no 443 or 415.
8. **Instruments missing**: tam-tam, clash cymbals, suspended-cymbal rolls, a concert snare, the open 34" bass drum by
   default, stopped horn, straight mute, the German (Oehler) and A clarinets, double horn, Wiener oboe and horn.
9. **Code against the project's rules**: hand-composed seeds in timpani.h:138/152 and horn.cc:244.

Each chapter ends with its own ranked list and a check for each item.


## Violin and viola

*Panel: the Konzertmeisterin (German school), the oboist (Paris/Vienna, period practice), the timpanist-acoustician,
the Hungarian double bassist, the Seoul-born cellist. Guests: a Cremonese violin and viola maker, a bow maker, a
violin restorer, a Viennese orchestral violist. The fiddle (GM 111) appears only as a contrast.*

**How we worked.** None of us could listen, so we measured. Every number below comes from the frozen binary
(`review/pj`), rendered dry at 48 kHz. We used `-note` for single keys (G3..C7 on the violin, C3..E6 on the viola,
2 s each), `-seq` for held notes at velocity 20/40/64/90/110/127, and `-play -room dry` for small MIDI files: held
notes, a detached and slurred scale, and a 13-note Romantic cantabile with `-style romantic`. We also used the body's
answer to a force on the bridge foot (`PJ_IMPOUT/PJ_IMPDUMP`, the method of `tools/test.py bowed_body_modes`). Our
analysis scripts are in `review/violin/tools/` (`an.py`, `vib.py`, `even.py`). Levels are dBFS; loudness is K-weighted
as in `tools/levels.py`. Anything we cite from memory and could not check here is marked *(to check)*.

### What is convincing

**Construction.** The model is a real bowed string, not a sample or a filtered sawtooth. It has four strings of 64 modes
in two planes, a Friedlander friction solve at every step (two steps per sample), a bow of 16 contact bands, a rocking
bridge, a tailpiece and a modal body with a sound post, bass bar and two f-holes. The restorer checked the setup
against the bench and found it sensible (`src/bass.cc:300-317`): feet 41 mm, strings 11 mm apart, bridge 33 mm,
after-length 1/6, tailpiece 14 g. The bow maker said the same of the bow: 60 g, balance 19 cm, hair 60 N, ribbon 10 mm
(`src/bass.cc:437-439`). The open strings are tuned in pure fifths from A 440 (`openFlat` {+3.9, +2, 0, −2 c},
`src/bass.cc:311`), which is what the Konzertmeisterin's Joachim-Flesch lineage teaches.

**Intonation.** The 42 chromatic violin keys from G3 to C7 (`-note`) mostly play within ±5 c of their target; the
median is +3 c. The open strings sit on their pure fifths: in a steady 2 s tone the open D measures +1.5 c against
equal temperament and the open G +3 c against its pure fifth. The viola's C3 to E6 also mostly stay within ±6 c.
Exceptions follow below.

**Louder is brighter above 4 kHz.** Step 1 of `Violin.md` worked. On the open A, from velocity 20 to 127, the 4–8 kHz
share rises from −53 to −34 dB and the share above 8 kHz from −99 to −58 dB. On the open G the share above 8 kHz
rises from −108 to −66 dB. The level rises 17–23 dB over the same velocity range, monotonically on every violin string
we measured:

| Violin, `-seq`, v20 → v127 | G3 | D4 | A4 | E5 | E6 |
|---|---|---|---|---|---|
| Level rise | 17.3 dB | 19.0 | 20.7 | 21.6 | 22.8 |
| Time to −3 dB of steady, v20–40 / v110–127 | 47–73 / 11–13 ms | 12–22 / 10–13 | 18–36 / 9–13 | 7–10 / 8–10 | 9–17 / 11–25 |

Soft starts on the G string take 50–70 ms and loud ones about 12 ms. That is the right direction: the bow speaks
slowly at pp, and a martelé speaks at once.

**Vibrato as a player shapes it.** On a stopped D5 held for 4 s at mf, the vibrato starts at ±5–8 c, grows to ±25 c
by about 2 s, and settles at 5.5 Hz (mf) to 6.8 Hz (f). Open strings and harmonics get none. These are the norms the
violinists among us were taught (a rate of about 5.5–7 Hz, Seashore's ~6.5 Hz *(to check)*). The Konzertmeisterin
considered the delayed, growing onset the most musical single feature we measured.

**Body.** The violin body's answer to a force on its foot peaks at 302 Hz (A0), 390 Hz (B1−) and 548 Hz (B1+), each
within 2.4 dB of the strongest. Published B1+ values are about 530–570 Hz, so 548 Hz fits *(to check)*. On
Dünnwald's bands (190–650, 650–1300, 1300–4200, 4200–6400 Hz) the "nasal" band lies 7.1 dB under the low band and the
"harsh" band 5.3 dB under the "brilliance" band. Those are the directions Dünnwald found in the better instruments
*(criteria from memory, to check)*.

**Evenness.** Across the violin's range the K-weighted level has a standard deviation of 2.8 dB. Harmonic-to-noise
ratios on steady mf tones are 34–39 dB, a clean but not sterile string.

**Phrasing.** With `-style romantic`, our 13-note cantabile was planned "sul D, 11 notes G4-G5, 2 slides". The viola's
version became sul G. The one-string planner and Flesch's B-portamento do what `Violin.md` (2026-12-11) describes.

### Objections, by who would raise them

#### The players (Konzertmeisterin, Viennese violist, cellist)

1. **The vibrato is too wide high on the string.** In the Romantic cantabile we measured the 5th–95th percentile
   half-range per note. On the violin it was ±19–30 c in the first positions and **±42 c on G5 and ±37 c on F5** (sul D,
   high position). The viola's version gave ±40 c on C5 and ±37 c on Bb4. The cause is in the code: the width is
   `vibNat` (12 c) × `lenK`, where `lenK` is the open length over the stopped length, up to 3.5×
   (`src/bassinst.cc:2938-2952`). That assumes the finger rolls the same millimetres everywhere. Players narrow the
   motion as they go up. Our recollection of measured violin vibrato is about ±15–30 c, rarely ±40 c *(to check)*.
   The Viennese violist: "±40 c at the top of a sul D phrase is a Slavic-opera wobble, not Viennese warmth."

2. **Forte notes go sharp, as if pushed with the left hand.** Open strings carry neither vibrato nor ring tuning, so
   they show it most cleanly. Against its own pure-fifth tuning, the violin's open G rises from +3 c at v20 to
   **+17 c at v127**; the viola's open G rises from 0 to **+21..+27 c**. With the tension modulation off
   (`PJ_BASS_TMOD=0`) the same notes rise only to +5 / +6 c. So 12–20 c comes from the stretching term
   (`src/bass.cc:3391-3397`, `eps = 0.5·min(e, 0.06)`, "at most ~+50 c"). A real string under a heavy bow goes slightly
   *flat* (Schelleng's and McIntyre-Woodhouse's flattening effect), not a sixth of a semitone sharp. In an ff chord the
   open strings now clash with the stopped notes the left hand tunes. The timpanist estimates the stretching term at
   2–6 c for a 1–1.5 mm Helmholtz amplitude with EA/T = 100 *(to check)*. Either the string's amplitude in the model or
   its EA (`kViolinStrings`, `src/bass.cc:87-90`: EA 4.3 kN on G) is too large. The owner has the same doubt about the
   piano (memory: piano-string-nonlinearity-doubt).

3. **Fast bow changes in forte.** On held open strings at v127, the pitch tracker finds a bow change every 0.7–0.9 s
   (A4: 0.67, 1.36, 2.05 s; G3: 0.16, 1.06, 2.15 s). At v64 there is one change in 2.3 s or none. The German school
   gets a sustained forte from arm weight and the contact point, not from bow speed; 0.8 s strokes sound like sawing.
   `Violin.md` already says bow economy (`PJ_BOW_SAVE`, `src/bassinst.cc:2695`) is off because "no arm weight [is]
   added yet".

4. **Each bow change leaves a sharp tail.** On a held open D (mf, `-play`), the change at 2.28 s gives a 6 dB dip for
   about 60 ms and 50 ms of unsettled pitch. That much is real. It is then followed by **+21 c falling to +3 c over
   about 80 ms** (fine trace, 25 ms windows). A good change is heard as a change of bow, not as a scoop. The cellist,
   from the studio: "on a close mic that reads as a tiny portamento on every change."

5. **Vibrato is also a 10–14 dB tremolo.** On the stopped D5 the 40 ms level swings 10–14 dB peak-to-peak once per
   vibrato cycle (from −26 to −37 dBFS). The same happens on E6 (9.9 dB) and in the cantabile (up to 13 dB on single
   notes). Real vibrato does modulate each partial strongly through the body's peaks. The overall level, however, is
   usually reported to swing a few dB *(to check: Fletcher & Sanders 1967; Mellody & Wakefield 2000)*. Two things
   likely add to it here: the fundamental sitting on B1+'s flank, and the "B1 split into 4 equal modes 30 c apart"
   (`src/bodymodes.cc:747`).

6. **The top octave is thin and does not change with dynamics.** On E6, A6 and C7 the 2nd harmonic is 14–31 dB under
   the fundamental and the 3rd 27–37 dB under. On E6 the centroid stays at 1326–1364 Hz from v20 to v127, and the 2nd
   harmonic actually gets weaker as the note gets louder (−17 → −23 dB). A Strauss or Mahler first violin at the top of
   the E string needs the bridge hill's bite. The Konzertmeisterin: "it reads as a flute playing *über* the orchestra."

7. **The centroid falls as the note gets louder.** It falls on every lower string: A4 1345 → 873 Hz, D4 1433 → 785 Hz,
   G3 1099 → 793 Hz from v20 to v127. `Violin.md` knows this: the band under 2 kHz grows faster than the band above.
   Bowed-string measurements generally show the centroid rising with dynamic *(to check)*.

#### The builder (Cremonese luthier)

8. **The viola is not a viola.** The default "ideal viola" (`PJ_VIOLA_IDEAL`, `src/bass.cc:3819-3846`) softens the
   plates and air until A0 sits at 187 Hz and B1−/B1+ at 303/363 Hz: the violin's resonances at 2/3, as in Hutchins'
   octet alto. The code itself lists what the built viola had: 224.6, 356.5 and 427.2 Hz. That was a real viola, whose
   body is "too small" for its tuning; this is where its veiled, nasal alto colour comes from, and why a quartet's
   middle voice does not sound like a small cello. The strings stay at 37 cm. An octet-alto body would need a much
   longer string and is not hand-held *(to check: about 50 cm body)*. The owner chose this by ear, and the panel does
   not overrule his ear. The luthier and the Viennese violist both ask that a real-viola body be kept as a choice,
   because the Classical and Viennese repertoire depends on that colour.

9. **A0 is a little high, B1− is still low.** A0 is pinned at 302 Hz, 1.5 semitones over the open D (`a0Tune`, the
   owner's choice); Cremonese violins usually sit nearer 270–285 Hz, around C#4–D4 *(to check)*. B1− at 390 Hz is still
   below the 430–480 Hz that `Violin.md` itself cites. Step 8 of the proposal is not done.

10. **The B1 split is not wood.** B1− and B1+ are each built as four equal modes 30 c apart. Real plates have one mode
    each, with Q 30–50. The split smooths wolves and adds "ring", and the luthier accepts it as a voicing choice. It
    should be named as that, not as physics, and it may feed the tremolo in item 5.

11. **The viola's E♭3 sounds an octave up.** `-note 51` on the viola is "played 312.3 Hz (+1207 cents), clarity 0.85".
    Its fundamental is 15 dB under the 2nd harmonic and its 3rd harmonic 23 dB under, so the period reads as the octave.
    `Viola.md` made this a test after the open E5 on the violin had the same fault ("a body fault"); it has come back on
    the viola's G string after the ideal-viola refit. The violin's open E5 is milder but related: in the `-seq` steady
    tones its fundamental is 6–15 dB under its octave at every velocity.

#### The bow maker

12. **Rosin is still a curve.** Friction is fixed: μs 0.9, μd 0.35, halfway at 8 cm/s (`src/bass.cc:56`). The thermal
    rosin model (Step 4, "the largest gain") is not built. The bow maker: "Rosin is a temperature, not a speed. Your
    attack and your bow-change noise both come from that."

13. **The violin's bow is rigid.** The elastic bow (`PJ_BOW_ELASTIC`, hair give, stick bounce) is on only for the cello
    (`src/bass.cc:429-430`). The violin and viola keep a rigid stick, so spiccato and sautillé are on-string imitations
    unless `PJ_SPICCATO` is set.

14. **The upper limit of the bow's drive is a fixed number.** The bow drives modes only up to `bowWmax` 0.9, a
    frequency of 6.9 kHz (`src/bass.cc:312`; `src/bass.h:114-125`), with the reach capped at about 7.5 kHz "from f on".
    This is the main reason the G and D strings put only **−58 to −83 dB** of their energy above 8 kHz (C4: −79,
    C#4: −80, C5: −83 dB; `-note`). The E string's share is −28 to −45 dB. The body-source split in `Violin.md` found the
    same gap against the 17 recordings: −21 dB against −5 dB at 9 kHz. The viola's C string has a second limit: 64 modes
    × 130.8 Hz stops at 8.4 kHz.

#### The maintainer (restorer)

15. **Strings too supple.** The inharmonicity B is still 6e-5 / 4e-5 / 3e-5 / 1.5e-5 (`src/bass.cc:87-90`). Percival
    measured 1.9–3.7e-4 on the G (`Violin.md` cites him). Step 5 is not done.

16. **The sound post cannot be moved by a millimetre.** It stands 14.5 mm behind the treble foot (0.65 of a 22 mm grid
    node). A restorer sets it 2–4 mm behind the foot and moves it in half-millimetres *(to check)*. At this grid the
    post cannot be the luthier's knob that `Violin.md` §8 hopes for; it can only switch between voicings.

17. **Uneven notes in the top octave.** B♭6 is −9 dB and −20 c, B6 +19 c, G6/A6 +9 c, E♭6–F6 +4..+6 dB (the known
    1.3–1.5 kHz peak), and A5–C6 −3..−4 dB. A player would hear B♭6 and B6 as out of tune in any scale.

#### Local culture (Viennese violist, Hungarian bassist, period-practice oboist)

18. **Fingering ignores style.** `pickString` (`src/bassinst.cc:560-590`) chooses a string note by note, greedily, with
    the same open-string cost (0.8) in every era. Only the sul planner looks ahead. Bach on a period violin wants open
    strings and the first position. Flesch wants open strings avoided in a cantilena. Viennese playing wants the
    expressive shift on the same finger. None of this is a per-note choice.

19. **Period practice is half done.** Baroque pieces get gut strings (`baroqueGutStrings`, `src/bass.cc:172`), the
    "bell" stroke, and vibrato only as an ornament: our scale was read "Baroque … vibrato: an ornament, long notes
    only". But the bow stays a 60 g Tourte bow, with no lighter, shorter Baroque bow and its natural decay within the
    stroke, and there is no low-pitch option (A = 415). The oboist also noted that the director added two mordents to a
    plain test scale.

20. **The fiddle is a violin with steel strings.** It is 3–7 dB louder at the same velocity (G3 v127 −25.0 against
    −31.6 dBFS) and its spectra are otherwise close. It plays A3 +12 c and G#3 +9 c. None of the idioms in `Violin.md`
    Step 7 exist yet: drones, shuffle, chop, slides into notes, cuts and rolls. The Hungarian bassist missed most the
    *kontra*: the village band's three-string offbeat chords on a nearly flat bridge. The fiddle's crown of 0.23 rad
    (`src/bass.cc:330`) is barely flatter than the violin's 0.26 and cannot play it.

### Improvements, most audible first

1. **Stop the forte pitch rise.** Measure the model's peak string displacement at v127 against published values
   (~1 mm on a violin G *(to check)*). Then lower EA (synthetic cores, ~50–60 × T) or the amplitude, so that the
   tension-modulation term gives no more than 3–5 c. *Verify:* `-seq "on 55 V …"` at v20 and v127 on the violin and
   viola open G. The gap should be ≤5 c, and `PJ_BASS_TMOD=0` against 1 should differ by ≤4 c.
2. **Limit the vibrato width up the neck.** Replace `lenK` up to 3.5× with something like √lenK, or cap the total at
   about ±28 c, scaled by era (Romantic wider, Viennese narrower). *Verify:* `tools/vib.py` on the Romantic cantabile;
   every note's half-range should be ≤30 c and G5 sul D ±25–30 c. Then a listening pair: the same cantabile, G4–G5 sul D,
   before and after, with the interesting part from 2 s.
3. **Let the bow drive the string above 7 kHz.** Raise or remove the 7.5 kHz cap on the bow's reach, at least at f–ff;
   it could scale with the bow bands rather than being one number. Extend the upper bank (`bankHi` 10 kHz) to about
   14 kHz. *Verify:* the share above 8 kHz on G3/C4/D4 at mf should rise from −64..−80 dB towards the recordings' level,
   and `Violin.md`'s split B(f) at 9.1 / 11.5 kHz should come within 5 dB of the 17 recordings.
4. **Add arm weight, then turn bow economy on.** In forte, add force at a fixed speed so that `PJ_BOW_SAVE` no longer
   loses 2.5–3 dB. *Verify:* a 2.5 s held v127 note should have ≤1 bow change and its level should stay within 1 dB of
   today's.
5. **Find the source of the 10–14 dB vibrato tremolo.** Render the same D5 with `PJ_BODY_B1_SPLIT=1` and with the bank
   off. *Verify:* the overall level's AM per vibrato cycle should fall towards a few dB while each partial keeps its own
   AM. Check this against a recorded violin's D5.
6. **Bring back the real viola as a choice.** For orchestral and Classical/Viennese viola parts, offer the built body
   (A0 ~225 Hz, B1 ~356/427 Hz), chosen by era or by the director. Keep the ideal viola for the owner's solo taste.
   *Verify:* `-imp`, and a quartet A/B on Beethoven op. 18/1 (`/home/jyrki/midi/strings`).
7. **Fix the viola's E♭3 octave and the violin's open-E balance.** *Verify:* `-note` over C3..E6 should report every
   note in its octave with clarity ≥0.9, and the open E5's fundamental should be within 6 dB of its octave.
8. **Make the bow change cleaner.** After a change the string should settle without the +20 c tail; look at the slip
   rate under the new stroke's force rise. *Verify:* in a 25 ms-window pitch trace of a held open D, the excursion
   should be ≤5 c after the first 40 ms.
9. **Give the top octave the bridge hill.** A6–C7 should have a 2nd harmonic within about 10 dB of the fundamental, and
   E6's harmonics should grow with velocity. *Verify:* the harmonic tables above, against `~/Music/violin*.wav`.
10. **Even out and retune B♭6/B6 and E♭6–F6.** Regenerate the bow-evening table after items 1–3. *Verify:* `-note`
    G3..C7 within ±6 c and with a K-weighted standard deviation ≤2 dB.
11. **Plan fingerings by phrase and era.** A small dynamic programme over positions, with the era's open-string cost and
    shift costs placed on semitones and on the same finger. *Verify:* fingering logs on the strings test set; ask a
    violinist to mark 32 bars of Mozart K. 458.
12. **The bow's physics.** Thermal rosin (Step 4), the elastic bow on the violin and viola, measured inharmonicity, and
    a finer post. *Verify:* Schelleng limits and Guettler diagrams against Saitis et al., and the time to Helmholtz
    motion in periods.
13. **Give the fiddle its idioms, including a flat-bridge kontra.** *Verify:* a reel and a Transylvanian *lassú*, judged
    by ear.


## Cello, double bass, harp and the string section

*The board: the Konzertmeisterin (German school), the oboist (Paris and Vienna, period practice), the
principal timpanist (doctorate in musical acoustics), the double bassist (Hungary, village string bands) and the
cellist (Seoul and New York, contemporary music, studio ear). Guests for this chapter: a cello and double-bass maker
from Mittenwald, a concert-harp builder and regulator, a string-section leader, and a harpist trained in the Paris
Conservatoire tradition.*

We could not listen. We measured. Every figure below comes from renders by the frozen binary
(`review/pj -play FILE.mid -director off`, default hall, 48 kHz stereo). The MIDI files were written for the test:
long notes at velocities 40/80/120, chromatic sweeps of 1.2 s notes at v64 and v100, one-octave legato and détaché
scales, single section keys, chords, and harp plucks held with the sustain pedal so the hands would not damp
them. Where a number from memory is not yet checked against a source, it is marked *(to check)*. Scripts and
renders are in `review/lowstrings/` (`py/*.py`, `mid/`, `wav/`, `dry/`).

### 1. What convinces us

**The bowed instruments are in tune and they speak.** Across the 1.2 s sweep (cello C2–E♭5, 40 notes at each of
two velocities), the median deviation from equal temperament is 2.3 c (v64) and 2.7 c (v100). Only one note in 40 is
more than 10 c off at each velocity. For the contrabass (E1–B3, 32 notes) the median is 3.3–3.4 c and no note is
more than 10 c off. At least 95 % of the energy lies on the note's harmonics for every note but one (that note is
treated in §2). Three things that are hard to get from a bowed-string model all show in the numbers: the fundamental
of C2 sits 20 dB under its 3rd and 5th partials, as on a real cello whose C string lies below the air resonance; the
sound speaks 40–60 ms after the key; and vibrato starts 0.53–0.64 s into a held note instead of at the bow's first
contact. The cellist: "the low register is honestly built. The C string is carried by its overtones, as it should be."

**The body is a maker's body.** The Mittenwald maker read `research/cello.md` and the body-as-modes section of
MANUAL.md. The plates, air halves, f-hole wings, post and endpin are on a floor. The left–right split of the air
gives dipole radiation, so overtones go out in different directions. Of the 190–215 modes, those under −70 dB are
dropped. "I have not seen a synthesizer that knows the bass bar and the post stand in different places." Without
the hall (`-room dry`), the cello's C2–G2 notes at v64 lie within 5.3 dB of each other (neighbour-to-neighbour SD
2.0 dB). That is as even as a good instrument.

**The harp's decay times follow the register.** With the pedal down, the broadband T60s are: C1 14.7 s, F1 10.8,
C2 8.1, A2 9.7, C3 8.7, C4 7.0, A4 4.7, F5 3.2, C6 1.65, G6 1.9 and C7 1.4 s. Tuning stays within ±6 c from 0.2 s
after the pluck (`py/harp.py`). Both the harp builder and the harpist accept this curve. Its research targets
(C4 7–9 s, A4 5–6) are met. C6 is a little short against its 2–3 s, and C7 a little long against 0.5–1 s. In the
code, the pedal discs retune the modes in place, gut partials are randomly a few cents off, the board is fitted to
Le Carrou's T1/A0 and phantom partials come from the tension. The harp builder: "The model is built from the things
I adjust when I regulate a harp."

**The string ensembles are played, not sampled, and the three behave differently.** Measured on one key (E4,
violins and violas):

| | rise 10→90 % | non-harmonic share < 4 kHz | release to −20 dB (with hall) |
|---|---|---|---|
| GM 49 strings | 34–185 ms | 1.3 % | 0.5–0.83 s |
| GM 50 slow strings | 224–700 ms | 1.0 % | 0.68–0.96 s |
| GM 45 tremolo | 65–112 ms | 19.5 % (29 % at E2) | 0.53–0.87 s |

So the three ensembles really differ. The slow strings enter player by player, and the tremolo is a rough,
grained texture, not an amplitude LFO: its summed envelope shows no common rate, because each of the 18 bows runs
on its own clock at 9.5–14 strokes/s (`src/bassinst.cc:1033`). The section leader: "That is what an unmeasured
tremolo is: no two desks together." The pizzicato section's chord rises 10→90 % in 46 ms at v90. Its open strings
ring on after the keys are let go, as real open strings do.

**The section's pitch spread is in a realistic range.** On twelve violins at E5, the power-weighted spread of the
fundamental is SD 6.4 c (2nd harmonic 5.8 c), and the envelope of the fundamental's band fluctuates by 3.6 dB SD
(slow strings 5.8 dB). That is a section, not a chorus effect. The cause is in the code: every seat has its own
cents, vibrato rate (±12 %) and depth (±30 %), delay, bow speed and starting point in the bow
(`src/bassinst.cc:1131-1152`). Bow changes are staggered by stand.

### 2. What the panel objects to

#### The player (Konzertmeisterin, cellist, double bassist)

1. **Wrong notes, now and then.** About 2 % of the cello's notes leave the Helmholtz motion.
   - *Cello G2 at v80, held 2.5 s* (`wav/cello_long_43.wav`, 4.9–5.9 s). From 0.95 s the partials sit at about
     115 Hz spacing (117.8, 229.5, 346.2, 459.5, 576.5, 804.8 Hz) with inharmonic lines between them, instead of the
     98 Hz series. At v40 and v120 the same note is clean.
   - *Cello D5 at v100, 1.2 s* (`wav/sw_cello_100_68.wav`). Only 1 % of the energy lies on D5's harmonics. The
     strongest lines are 723 Hz (716–736 Hz) and 1447 Hz, which is about the 5th partial of the open D string (F♯5),
     with a line at 536 Hz. The same note at v64 is clean.

   The cellist: "One cracked note in fifty would end a recording session." The contrabass's 64 sweep notes had none.
2. **The contrabass hardly vibrates.** Its long notes at D3 and D4 have 6–9 c peak-to-peak at 2.4–5.9 Hz, the size of
   the pitch tremor the MANUAL describes ("the stopping finger trembles by a few cents"). The cello at E4 has 36–51 c
   and at A4 about ±32 c. The Hungarian bassist: "In Brahms or Bruckner the basses vibrate on every long note,
   slower and narrower than the cellos, but you hear it *(to check: about ±10–20 c at 4.5–5.5 Hz)*. In a village
   band the bass does not vibrate at all, and that is right. Which of the two is a question of style, and the
   director should decide it per piece."
3. **The cello's long notes sit sharp in the upper register.** At A4 the held note is +12.9 c at v80 and +19.7 c at
   v120, and the vibrato is centred about +10 c (its dwell peaks are at 434.7 and 451.2 Hz). A5 is +26.9 c at v120
   and +28.9 c at v40. The same notes in the 1.2 s sweep are within 3–8 c. So the pitch drifts upward the longer a
   high note is held (string-tension or bow-force drift, not the player's intonation). The Konzertmeisterin: "A
   cello that goes sharp over a long note pulls the whole section up."
4. **The loudness does not follow velocity evenly from note to note.** From v80 to v120, C2 gains 0.0 dB, G2 3.5 dB,
   D3 6.7 dB and A3 12.3 dB. Over a one-octave scale at one velocity, the peak levels spread 7.3 dB on the cello and
   10.7–12 dB on the contrabass.

#### The builder and the maintainer (Mittenwald maker, harp regulator)

5. **The contrabass's E and A notes are weak, and the weakness is the instrument's, not the hall's.** In the v64
   sweep, the hall render has E1 −35.2, A1 −36.0, E2 −37.0, E3 −39.8 and F♯3 −38.6 dB against neighbours of −25 to
   −28 dB. The level spread is 18.3 dB with a neighbour-to-neighbour SD of 6.3 dB. In the dry room E2 is still 8 dB
   and E3 7 dB under their neighbours. The maker: "A bass with dead E and A notes goes back to the shop. Either the
   modes sit on those pitches or the `tools/bowlevels.py` table that evens the notes is out of date for this body."
   The project's own notes say to re-measure the bow levels after body changes (memory: *Felt bank 0.1*).
6. **The hall adds ±5 dB from semitone to semitone in the bass.** Hall minus dry, cello at v64: E2 +6.5, F2 −4.8,
   G2 +5.9 dB. Contrabass: A1 −5.8, F♯2 −7.0 dB. The hall (2500 m³, RT 1.8 s, Schroeder frequency about 54 Hz) is
   built from 16/32 delay lines (`src/room.cc:114-116` says so: "its peaks and dips"). One fixed seat in a real hall
   also varies, but two ears and moving players average it out; a mono or fixed-mic render keeps it. The timpanist:
   "That is the room picking favourite notes, not the cello."
7. **The harp's lowest wires are too weak.** C1 peaks at −36.1 dB against C2 at −21.0 and F3 at −16.1. The MANUAL
   admits C1–D1 are 10–18 dB under the middle, against FluidR3's 5 dB. The harp builder: "The bottom octave is the
   harp's foundation in Ravel and in the orchestra. It must be heard as a pitched thud, not a rumour."
8. **The harp's dynamic range is narrow at the top and its colour does not change with force.** From v16 to v127 the
   peak range is 21.5 dB at C2, 24.8 dB at C4 and 12.8 dB at C6. The spectral centroid does not move with velocity:
   C4 runs 265→282 Hz and C2 312→304 Hz. The MANUAL says 33 dB. The harpist: "A real fortissimo pluck is also
   *harder*: the string slaps the finger and the neighbouring strings buzz. Here louder is only bigger." Disc buzz,
   xylophonic sounds, pedal glissandi and bisbigliando are listed as not built (MANUAL "Not yet").

#### The section leader and the recording ear

9. **The section bass is out of phase between the two channels.** In the band where the basses' energy lies
   (30–120 Hz, −4.6 dB of their total), the three section basses on E1 (GM 49) have an inter-channel correlation of
   −0.63, and the side signal is 6.4 dB above the mid. The mono sum loses about 9 dB of the bass fundamental against
   an in-phase pickup. The solo contrabass is fine: its mid is 9 dB above its side. `PJ_DIPOLE=0` changes nothing
   (−0.64), so the cause is not the body's dipoles. It lies in how the section's seats reach the microphones or in
   the room's low end. The cellist: "This fails a broadcast mono check, and on loudspeakers the basses have no
   centre. I would flip a polarity on the console before anything else."
10. **The orchestra is a line, not a stage.** `src/ensemble.cc:229-236` puts the 24 players in one row,
    0.45 m apart, high instruments on the left. There are no desks, no depth and no arcs (`PJ_STRINGS_FACE` stays off,
    `ensemble.cc:250`). The measured image is narrow. Violins alone (E6) are only +1.4 dB to the left in the
    500–2000 Hz band. The basses alone are not clearly right (+2.0 dB *left* in 30–120 Hz, −4.0 dB in 120–500 Hz).
    In a chord, the clearest cue is −6.2 dB toward the right in the 120–500 Hz band. `OrchestraConfiguration.md`
    has the right plan (one stage, one hall), but nothing in `src/` implements it yet: a solo cello, a harp and a GM
    49 section each sit in the middle of their own room. The harpist: "In this hall the harp sits left, behind the
    violins, and you hear it come from there."
11. **The section sizes and ranges are wrong for an orchestra.** `src/stringsect.cc:65-70` has 12 violins (one
    section, no first and second violins), 6 violas, **3 cellos** and 3 basses. Cellos range only from 36 to 60, and
    basses from 28 to 43 with one key. With twice as many violas as cellos the middle is heavy and the tenor is thin;
    a 24-player string orchestra is more like 7-6-4-4-3 or 8-6-4-4-2 *(to check)*. With the chord C2–G5, each cello
    took its own note (three keys, three cellos), so the "cello section" in a chord is three soloists. A cello line
    above C4, which is routine in Tchaikovsky or Brahms, is given to the violas.
12. **Each seat's mistuning is the same on every note.** `seatCents_ = 6 * u()` (`src/bassinst.cc:1135`) is drawn once
    per seat. A desk that is 5 c sharp is 5 c sharp on every note of the piece, so the beating between two given
    players is the same on every unison. The section leader: "Real intonation spread depends on the note and the
    shift, and the players correct it by ear within a second." The bowed strings already listen to each other's
    vibrato rates (`PJ_STRINGS_LISTEN`); pitch could be heard the same way.

#### The period-practice view (oboist)

13. The director treats the Bach Prelude correctly as Baroque: vibrato only as an ornament on long notes, by-figure
    bowings, 382 strokes with 191 down-bows (from the render log). That is good. But the GM 49/50 ensembles have one
    sound for every era: the same bow place, vibrato and seating in a Corelli concerto grosso as in Mahler. A Baroque
    band of about 4-4-2-2-1 with less vibrato, the continuo in the centre and the violins facing each other is in the
    plan, not in the code.

### 3. Ranked improvements (most audible first)

1. **Make the section bass correlate between channels.** Trace why the GM 49 basses' 30–120 Hz band is anti-phase
   (correlation −0.63, side +6.4 dB over mid). Start with the room's low-frequency output at two mics for a source
   at x = +5 m, then the seats' paths. *Verify:* render `mid/str_one_28.mid`. The 30–120 Hz correlation should be
   > +0.3, and the mono sum (L+R)/2 within 3 dB of the stereo level in that band. Repeat for the chord file.
2. **Stop the cello's wrong-regime notes.** Run every cello key at v30–127 in steps of 10, held 1.2 s and 3 s, and
   flag any note whose harmonic share (`py/sweep.py`'s `harmfrac`) is under 0.8 or whose median is over 20 c off.
   Today G2 at v80 held (3 s) and D5 at v100 fail. Fix by keeping the bow force inside the Schelleng band for each
   note's bow position, or by having the player react when the regime is lost, as a cellist does within a period or
   two. *Verify:* 0 flagged notes in 800 or more.
3. **Even the contrabass's E/A family.** Re-measure `tools/bowlevels.py` on the current body. Find out whether
   E1/A1/E2/E3 coincide with modes that draw energy (or with the twist/catch changes of 2026-12-10). *Verify:* the dry
   v64 sweep's neighbour-to-neighbour SD falls from 4.4 dB to ≤ 2.5 dB (the cello's is 2.0) and no note is more than
   5 dB below the mean of its two neighbours.
4. **Fix the hall's low-frequency colouring of single notes.** Use more delay lines below 150 Hz, or average the
   seat's response over a few positions. *Verify:* hall minus dry per semitone, cello C2–G2 and contrabass E1–G2,
   has an SD ≤ 2.5 dB (today about 4 dB, swings +6.5/−7.0).
5. **Seat the orchestra.** Implement `OrchestraConfiguration.md`: one stage and one hall, desks in arcs, first and
   second violins, cellos inside right and basses behind them (or German seating by era), the harp left behind the
   violins, and `PJ_STRINGS_FACE` on. *Verify:* in a v80 chord, the violins alone are ≥ 6 dB left and the basses
   ≥ 4 dB right in their own bands, and a harp part is ≥ 4 dB left in 500–4000 Hz.
6. **Correct the section sizes and ranges.** Use 14 violins split 8/6, 4–5 violas, 4–5 cellos and 3 basses (or a
   per-era table). Raise the cellos' range to A4 or higher and let the basses split two keys in octaves. *Verify:*
   `PJ_STRINGS_LOG`-style counts show that a three-note low chord gets at least 2 cellos per note, and a cello-range
   melody up to A4 stays with the cellos.
7. **Give the contrabass vibrato by style.** Use about ±10–15 c at 4.5–5.5 Hz on long notes in Romantic orchestral
   pieces, and none in folk or Baroque continuo, as the director chooses. *Verify:* long D3 at v80 measures 20–30 c
   peak-to-peak in a Brahms file, and under 8 c in a string-band file.
8. **Hold the cello's high long notes at pitch.** Find where the +10–29 c drift at A4–A5 comes from. *Verify:* the
   long-note median at A4 and A5 is within ±6 c at all three velocities, the same as the 1.2 s notes.
9. **Make velocity map evenly to loudness on the cello.** *Verify:* v40→v120 gives the same dB step (±3 dB) at C2,
   G2, D3 and A3. Today it is 14, 13, 23 and 25 dB, and C2 does not grow at all from v80 to v120.
10. **Strengthen the harp's bottom octave and give the ff pluck more edge.** Raise C1–G1 toward 5 dB of the middle,
    as recorded harps are. Add the string's slap against the finger and disc buzz at high amplitude, so the centroid
    rises with velocity. *Verify:* the C1 peak is within 8 dB of C2, the centroid at C4 rises ≥ 30 % from v40 to v127,
    and the C6 range from v16 to v127 is ≥ 20 dB.
11. **Let section intonation be note-dependent and corrected by ear.** Draw each seat's error per note (from the
    seat's stream plus the note) and let it decay toward the section's mean over about 0.5 s. *Verify:* the
    beating envelope on two successive unisons with different keys is uncorrelated between the notes, and the
    pitch spread SD stays at 5–8 c.

### Summary of the board

The low strings and the harp are built from more physics than any sampled orchestra: in tune within 3 c, the right
spectral balance in the low register, a decay curve that matches the research, and three string ensembles that
measurably differ. The faults that matter are not of colour but of reliability and placement: about 2 % of cello
notes slip out of Helmholtz motion, the contrabass loses its E and A notes, the section bass cancels in mono, and the
orchestra stands in one row in the middle of a private room. Fix those four, and the panel would put these strings in
front of a recording engineer.


## Flute, piccolo and clarinet

*Panel: the Konzertmeisterin, the oboist (Paris/Vienna, HIP), the principal timpanist (acoustics), the Hungarian double bassist, the Seoul/New York cellist. Guests: a Boehm flute maker (headjoint cutter), a clarinet and reed maker from the German (Oehler) tradition who also knows the French Boehm clarinet, a woodwind repair technician, and a flautist from the French school.*

**How we measured.** We could not listen, so we measured. Every figure below comes from the frozen binary `review/pj`, run as `-play FILE.mid -room dry` (48 kHz, stereo summed to mono) or `-inst X -note N -dyn D` (the bare model, with no velocity gain). The MIDI tests (chromatic scales, four velocities on six pitches, 4-s long notes, a 23-note cantabile phrase, slurred and tongued leaps, 8 and 12 notes/s repetitions, the clarinet's break) and the numpy/scipy scripts (`scale.py`, `dyn.py`, `iso.py`, `vib.py`, `melvib.py`, `trans.py`) are in `review/flutes/`. "H2 −8" means the 2nd harmonic is 8 dB under the fundamental. "Noise" is the energy between the harmonics as a share of the total. Pitches are **sounding** unless we say "written". Figures we quote from memory are marked *(to check)*.

### What is convincing

1. **Real geometry, real jet physics.** The flute is a measured Pearl PF‑661 (Dickens, UNSW; `src/flute.h:1-10`). It is driven by a dispersive jet (the Verge/Fabre/de la Cuadra model) with a lung–glottis–mouth–tongue–lip chain, and it has an undercut embouchure (`src/flute.cc:423-434`) and a B foot. The keys puff and click about 24 dB under an mf note (`src/tube.cc:64-74`). The flute maker said this is the first synthesizer flute whose head can be argued about in millimetres.
2. **Intonation in a performance.** In `-play` every note is close to equal temperament: flute B3–C7 within ±5 c (worst G#6 +4.8 c), piccolo D5–B7 within ±1 c, clarinet D3–G#5 within ±5 c. The bare model shows the flute's real behaviour, where harder blowing sharpens: D4 goes −13 c at dyn 0 to +12 c at dyn 1, G4 −1 to +14 c. The player's ear then corrects it, as a flautist does by rolling in and out.
3. **The clarinet's odd harmonics.** At mf, E3 measures H2 −20, H3 −4, H4 −20, H5 −8, H6 −25 dB. D3 keeps odd above even up to the 9th harmonic (H9 −12 against H8 −23 and H10 −27). At ff the even harmonics come back above about 2.5 kHz (A3 ff: H11 −12, H12 −12, H13 −7), as they should above the tone-hole lattice cutoff (Benade, about 1.5 kHz *(to check)*). In the clarion the odd/even contrast is weaker (B4 written C#5: H2 −21, H3 −6), which is also right. The timpanist called this "textbook, in the good sense".
4. **The clarinet's dynamics come from the reed, not a fader.** With the bare model from dyn 0 to dyn 1, A3 rises 16.4 dB and its spectral centroid rises from 1.8 to 7.9 × f0; E4 rises 12 dB and 1.2 to 3.9 × f0. That is the beating reed brightening as it should.
5. **The break.** Slurs F4–B4 (sounding) and back across written Bb4/B4 settle in 5–45 ms with no wrong-register frames.
6. **Articulation.** Repeated notes at 8/s and 12/s are clearly separated: median gaps of 34/27 dB on the flute, 47/36 on the piccolo, 42/28 on the clarinet. The director plans double tonguing for the flutes' fast runs.
7. **Where the director plans vibrato**, the flute's rate is 4.8–5.7 Hz. It is placed on long notes at a phrase's end or high point, as a musician would place it.
8. **The classical clarinet plays without vibrato** (`src/reedplayer.cc:443-447`). The clarinet maker said this is correct for German and Viennese orchestral playing.

### Objections

#### The player (flautist, violinist, clarinettist)

- **The flute's low octave is too pure and too weak.** From C4 to F4 at mf: H2 −8 to −10 dB, H3 −25 to −31 dB, H4 −12 to −15 dB, centroid 1.3 × f0. A real low-register flute at mf–ff has H2 and H3 near the fundamental or above it (Fletcher & Rossing; the "reedy" low register *(to check exact levels)*). The odd notch (H3 15 dB under H4 on every note of the first octave) suggests the jet's offset `e.y0` (`src/player.cc:800-802`) cancels the third harmonic. The level row confirms that something is missing: the key row's first six keys of the flute row are pinned at the +10 dB clamp to bring the low notes up to the fonts (`src/gmkeys_data.h:136`). That row is a patch over a spectral problem.
- **Flute dynamics are mostly a fader.** In the bare model, pp to ff moves D4 by 6.1 dB, G4 by 4.5 dB and A5 by 4.3 dB. In `-play`, isolated G4 notes span 23 dB from v20 to v100 while the centroid moves only from 1.50 to 1.63 × f0. A pp sounds like a quieter mf. Velocities 100, 115 and 127 render **identically** (G4 −23.6 dB, A5 −20.5 dB, clarinet E4 −22.6 dB, piccolo −26.4 dB), so there is no fortissimo above v100; we suspect the ceiling of `velocityRemap` against `src/velgain_data.h:42` *(to check)*. The project already knows the cause: "The model's jet saturates" (`weaknesses.md:321-328`). The flute's high register cannot be played pp at all: it "holds its register only from about mezzo-forte's breath" (MANUAL.md, the flute family section).
- **There is almost no vibrato, and none by default.** A 4-s G5 or C6 in a two-note file has no vibrato (±0.5 c, ±0.2 dB), because the director finds "too few notes to read". `-note` gives none either. In the cantabile phrase, the vibrato that does arrive measures ±3 c in pitch, ±0.36 dB on H1, ±0.7 dB on H2–H3 and ±1.7–2.7 dB on H4. That comes from a breath pulse of 5 % of the pressure (`Vibrato.md:100`, `src/player.cc:849-870`). The French-school flautist said a Moyse or Rampal-lineage vibrato moves the upper partials by several dB and is clearly heard *(to check: Fletcher 1975's harmonic swings)*. What we measured is a near-straight German tone.
- **A ff long note after mf comes out softer.** In the four-velocity file, each v115 whole note was read as an accent (the log reports "5 accents"). Its body sank 3–4 dB *under* the v80 note before it: A5 settled at −18.3 dB against −14.5 dB. The Konzertmeisterin: "ff on a whole note is a level, not an accent."
- **Every isolated soft long note swells.** v20 and v45 notes rise about 6 dB over 0.5 s and then sag (the volume lines in the Romantic style). That is pleasant once and mannered on every note.
- **Intonation is exactly equal temperament.** In the phrase every note is within ±3 c, the leading tone C#5 included (+0 c). The violinist and the oboist expect leading tones and expressive degrees 5–10 c high in a solo line, and just thirds in a chord. Only the `-live` flute pool has an adaptive intonation (MANUAL.md, "the pajupilli intonation").
- **The clarinet has no altissimo.** Its compass is written E3–C6 (`src/designs.cc:11`, `:1355`, `"clarinet", -2, 52, 84`). MANUAL says outright: "the altissimo needs the player's vocal tract". In `-play` our chromatic run reported "12 over its compass … folded down by octaves" (`src/midifile.cc:2395-2400`), so every note above sounding Bb5 drops an octave. Orchestral clarinet parts reach written G6/A6 regularly. In Romantic repertoire this is the most audible fault in the chapter.
- **The throat B♭ (written) is the loudest note on the instrument.** In a tongued run at v80: sounding F4 −28.3, F#4 −26.9, G4 −24.5, **G#4 −12.7**, A4 −24.7 dB, and the slurred run is the same (−14.7). That is 12 dB over its neighbours. On a real clarinet this is the weakest, stuffiest note. The bare model has G4 −35.3, G#4 −31.3, A4 −23.4 dB. The key row adds +8.2 dB at key 68 and −5.1 dB at key 69 (`src/gmkeys_data.h:134`), and because the key row works by remapping the breath, not as a gain, it overshoots.
- **The top of the clarion fails.** Sounding A5 plays −10 c and B♭5 +10 c (written B5/C6). Tongued, B♭5 first sounds the chalumeau note a twelfth below (311 Hz, as loud as the note) for about 90 ms, takes 175 ms to reach 90 % level, and carries noise at −11 dB against −25 to −35 dB elsewhere. The project lists this note as open (`weaknesses.md:137`, "the clarinet's 82").
- **A slurred leap down C5 → E3 stays on the twelfth.** The whole 0.3-s E3 sounds B4 (peak at 491 Hz). A player might crack it, but would not sustain the overblown note.

#### The builders

- **Flute maker.** Leaving out silver, gold and wood is defensible: blind tests found the wall material inaudible (Coltman 1971 *(to check)*). Leaving out the *head* is not. There is one headjoint: one embouchure cut, one taper, one wall height, and every tone hole has the same 1.9 mm chimney (`src/flute.cc:22`). A wooden flute or a soldered-hole flute has taller chimneys and a different riser, which changes the third octave and the response. The maker offered a riser height and an undercut angle as the two parameters most worth exposing.
- **Piccolo.** Its conical bore ends at 8.4 mm "as the books give it; no maker's figures found" (`src/flute.cc:65-69`). The maker can supply measured grenadilla bores. In the measurements the piccolo is hissy: noise is −14 dB of the total at sounding E6, with the inter-harmonic bands at −17/−18 dB from 4 to 16 kHz (the flute's G4 −33/−37). Its second octave is also richer than its first or third: E6 centroid 2.2 × f0 with H2 −4, H3 −2 dB, against 1.4 × f0 on either side. A good piccolo is cleanest in its middle octave.
- **No nonlinear tone-hole losses on the flutes.** The code says so itself (`src/instruments.cc:685-687`). Because of that, the real vented D#5 does not work and a closed substitute is used, which loses "the vent's veil". The maker said venting is half of what a Boehm scale is.
- **Clarinet maker (Oehler/Boehm).** Only the French Boehm B♭ exists: a 14.6–14.8 mm bore and a single reed of h0 0.42 mm with a closing pressure of k·h0 ≈ 3.4 kPa, blown at 1.6–2.1 kPa (`src/designs.cc:14`, `:72`). In Berlin the German clarinet is the instrument of the orchestra. It differs in bore and bell, has its own mouthpiece facing, and uses narrower, harder reeds tied with string. The result is a darker clarion and different throat tones *(to check: bore figures)*. There is no A clarinet (Brahms, Mozart; sounding down to C#3), no E♭ and no bass clarinet. The absolute pressures look low against measured players' 3–6 kPa *(to check)*, although their ratio to the closing pressure, about 0.5–0.6, is in the playing range.
- **The throat tones** F4 and G4 (written G4, A4) come out almost as sine waves: H2 −26/−28, H3 −24/−27 dB, centroid 1.1–1.4 × f0. Real throat tones are veiled, but not that bare, and players add right-hand resonance keys. Neither is modelled.

#### The maintainer (repair technician)

- The key puff and landing thud are a nice touch. The instrument is otherwise *perfectly maintained*: no pad leaks, no sticky G# pad, no worn tenon cork. He would not add those to the default; as an optional "student instrument" knob they would be realistic.
- Moving the alto and bass flutes' cork to tune the third octave (`src/flute.cc:126-133`) is what a technician does. He approved.
- **The tools disagree with the performance.** `-inst piccolo -scale` reports C#7 at **−1209 c** (an octave low), while `-play` plays it at 0 c. The flute's `-scale` shows D#6–G#6 at +8 to +21 c, which `-play`'s ear hides. The clarinet's `-scale` shows A5/B♭5 at +9/+10 c. A technician trusts the bench test, and here the bench test reports faults that `-play` hides or does not show.

#### The local-culture voices

- **French flute school.** The panel expects vibrato as the voice of the tone, *son filé* pianissimi in the third octave, and colour changes at constant level. All three are missing: vibrato depends on the director, the third octave cannot be played pp, and timbre hardly changes with dynamics.
- **The Hungarian bassist.** In village bands, and in klezmer, the clarinet (and the tárogató) bends, scoops, cries and uses a jaw vibrato. Here the jaw vibrato exists only when the director reads a jazz piece (`src/reedplayer.cc:443-447`), and the lip bend is capped at 60 c down and 25 c up (`src/reedplayer.cc:136-142`). The Rhapsody in Blue glissando and the folk *sírás* are out of reach.
- **The Seoul/New York cellist (contemporary and studio).** Flutter tongue (23–31 Hz, each player their own) and key clicks exist. Harmonics, whistle tones, jet whistle, tongue ram, singing-and-playing, multiphonics and slap tongue are "not yet" (MANUAL.md:5321-5347). Close-miked, the piccolo's hiss will be the first thing a studio engineer notices.
- **The HIP oboist.** The baroque flute (contrast only) is honestly built: one key, cone 19 → 11.6 mm, and forked notes weaker (F4 rms 0.0133 against E4 0.0200). But it plays at a′ = 440 in equal temperament (`-scale` within ±3 c except A6 +16), with no 415 or 392 pitch and no unequal temperament. There is no classical boxwood clarinet for Mozart.

### Ranked improvements (most audible first)

| # | Change | How to verify |
|---|---|---|
| 1 | **Clarinet altissimo** to at least written C7 (sounding B♭6), using the reed player's vocal tract that already exists (`Embouchure::tract`) together with real altissimo fingerings. | `-inst clarinet -scale` reaches sounding B♭6 within 10 c; a run to written G6 logs **0** notes folded; `trans.py` shows every slur into the altissimo in register within 60 ms. |
| 2 | **Throat B♭ level**: refit keys 66–70 of the clarinet row so the remapped breath does not overshoot; target throat B♭ 2–4 dB *under* sounding A4. | `break_clar.mid`: neighbours within 3 dB, throat B♭ lowest. |
| 3 | **Flute low-register spectrum**: let the jet's swing and offset produce a real 3rd harmonic (mf C4: H2 0 to −5, H3 −8 to −15 dB; ff above H1); then pull the +10 dB key-row clamp back. | `scale.py` H columns; the refitted `gmkeys` flute row within ±4 dB. |
| 4 | **Dynamics by breath**: a jet whose swing grows with its speed (the open `weaknesses.md:328` item), so flute and piccolo get ≥12 dB and ≥1.5× centroid from pp to ff by the model, and pp in the 2nd–3rd octave. Make v100/115/127 distinct. | `-note -dyn 0/0.5/1`; `iso.py` levels strictly increasing to v127. |
| 5 | **Flute vibrato**: on by default on long notes even without a director reading, at about 10–12 % pressure depth for the French/modern style and less for German or HIP styles. | `vib.py`/`melvib.py`: 4.5–6 Hz, H1 ±1–2 dB, H3–H4 ±3–6 dB, pitch ±5–10 c. |
| 6 | **A ff whole note is not an accent**: velocity jumps on notes of a beat or longer keep the body at the key's level. | `dyn_*.mid`: body level monotone in velocity on every pitch. |
| 7 | **Clarinet upper clarion** (written B5, C6): rework the register vent's size and place in the design (`weaknesses.md:137`). | Tongued v40–v115: in register within 40 ms, ±5 c, noise ≤ −25 dB. |
| 8 | **Wide slurred leaps down** on the clarinet land in their register. | A leap matrix through `trans.py`: 0 notes on the twelfth. |
| 9 | **Piccolo**: about 8 dB less breath noise in its upper two octaves and a purer middle octave; a measured bore. | Noise share ≤ −22 dB; E6 centroid ≤ 1.6 × f0. |
| 10 | **German (Oehler) B♭ and A clarinets**, then E♭ and bass, as Design variants (bore, bell, mouthpiece facing, reed). | Spectra against published Oehler/Boehm comparisons *(to check source)*; compass to sounding C#3 on the A clarinet. |
| 11 | **Expressive intonation** in solo lines (leading tones +5–10 c) and just tuning in held chords, as the `-live` flute pool already does. | The phrase's pitch table: leading tone +5 to +10 c; chord thirds −10 to −14 c. |
| 12 | **Tools agree with the performance**: fix `-scale`'s piccolo C#7 octave error and report the flute's third octave as played. | `-scale` against `scale.py` of `-play`, within 5 c. |
| 13 | **Extended and folk techniques**: flute harmonics and whistle tones, clarinet glissando (larger bend range with finger slides), klezmer/Hungarian jaw vibrato chosen by style, slap tongue. | Each a short `-seq` test with its measured spectrum or pitch track. |

**The panel's verdict.** The physics underneath is serious and often right: the clarinet's reed and odd harmonics, the flute's blowing-sharp behaviour, the articulation, the intonation. What a Berlin section would hear first is a clarinet with no top, a throat B♭ that shouts, and a flute that is too pure in its low octave and plays dynamics on a fader with almost no vibrato.


## Oboe, English horn and bassoon

*Led by the oboist (Paris and Vienna, period practice), with the Konzertmeisterin, the timpanist-acoustician,
the Hungarian double bassist and the Seoul/New York cellist. Guests: an oboe and English-horn maker, a reed
maker for oboe and bassoon, a bassoon maker from the Heckel tradition who also knows the French basson, and a
Viennese-born player of the Wiener Oboe.*

The panel could not listen, so it measured. Everything below comes from the frozen binary
(`review/pj`), rendered at 48 kHz in `-room dry`, mostly with `-director off`, from small MIDI files in
`review/reeds/`. The files were: chromatic scales past the top of each compass at v80, 0.35 s tongued;
four velocities (15/40/80/120) held 1.6 s on five or six pitches, once with volume lines on and once with
`PJ_LINES=0`; isolated single notes at v10/30/64/100/127; slur sequences with octave and wide leaps;
repeated tonguing at 8 and 12 notes/s; and two phrases ending on 3 s notes with the director on. The
analysis was harmonic envelopes pooled over notes in 1/6-octave bands, centroid, the share above 2 kHz,
pitch tracks every 10–30 ms, vibrato spectra and the noise floor between harmonics. Where the panel quotes
published values from memory, it marks them *(to check)*.

### What is modelled

The three are waveguide cones driven by a reed: a damped mass–spring with Bernoulli flow and swept volume,
solved with the first cell every sample (`src/reed.h:1-17`). The tone holes have pads, chimneys and
nonlinear vortex losses. Every fingering is fitted by least squares (`tools/design.py` → `src/designs.cc`),
and a player calibrated per note sets lips, breath and damping (`src/reedplayer.cc`).

| | Oboe | English horn | Bassoon |
|---|---|---|---|
| Bore points / length | 7 / 623.7 mm (`designs.cc:81-82`) | 7 / 938 mm, plain flare to 48 mm (`:147-148`) | 5 / 2625.5 mm, one cone (`:203-204`) |
| Holes | 17, one per semitone + 2 octave vents | 17, the same scheme | 21 incl. 2 flick vents |
| Reed fr, 1/Q, slit | 3000 Hz, 0.9, 7 × 0.25 mm; blades meet from 55 % | 2000 Hz, 0.9, 8 × 0.4 mm | 1100 Hz, 0.35, 13 × 0.6 mm; slams (meetAt 1) |
| Built compass | Bb3–C#6 | written Bb3–C#6 (sounding Eb3–F#5) | Bb1–F4 |
| Sample rate | 48 kHz | 48 kHz | **24 kHz** |

What is not modelled: oboe bell vent or bell lip, the English horn's bulb (stated in `EnglishHorn.md`),
forked/left F and the other alternative keys, the bassoon's whisper key and half-hole technique (the
second register uses two vents instead), the boot's U-bend and doubled bore, any reed variation (gouge,
scrape, wire, age, moisture), and no Wiener oboe, Baroque oboe, oboe d'amore, French basson or
contrabassoon.

### What is convincing

- **Tuning inside the built compass.** On the oboe scale, Bb3–C#6 sits within ±11 c of equal temperament
  0.12–0.33 s into tongued notes; only Bb3 (+11) and Bb5 (+7) exceed 5 c. On the English horn every note is
  within ±5 c except sounding F#5 (+26 c). On the bassoon 28 of 32 notes are within ±12 c; the outliers are
  B1 +21, D3 −19, A3 −12 and A#3 −9 in a fast scale. After the attack, a held note is very steady: oboe
  C5 for 4 s, pitch sd 1.1 c, level sd 0.04–0.28 dB.
- **Register breaks are seamless in level and colour.** Oboe C#5 to D5 (onto the octave key): −27.8 to
  −26.7 dB, centroid 2372 to 2140 Hz. Bassoon F3 to F#3 (onto the vent): −25 to −24 dB. The
  Konzertmeisterin noted that real players work hard for this.
- **Stepwise legato is quick and clean.** Oboe slurs in seconds and thirds settle within 20 c in
  7–19 ms; the English horn takes 7–23 ms (one 75 ms). These are wind-player numbers, not sampler
  crossfades.
- **Detached playing.** Repeated notes at 8 and 12 per second are fully separated (dips −45 to −68 dB on
  oboe and English horn, −30 dB on the bassoon, whose bore rings longer), with note-to-note level sd
  0.6–0.9 dB. That is a steady, professional tongue.
- **The family's colours are ordered correctly.** Centroids on a G-ish mid note, raw `-seq`: oboe 2080 Hz,
  English horn 1597 Hz, bassoon 1386 Hz. The share above 2 kHz is −4.7, −7.5 and −11.3 dB.
- **Formants partly right.**
  - The English horn's pooled envelope peaks at 0.95–1.2 kHz, the region usually given for it (~1 kHz,
    Meyer *(to check)*).
  - The oboe has a secondary peak at 2.7 kHz (literature 2.7–3 kHz *(to check)*).
  - The bassoon has its secondary peak at 1.07–1.2 kHz (literature ~1.15–1.25 kHz *(to check)*).
  - The lowest bassoon notes put their strongest partials near 470–580 Hz (Bb1: harmonics 8–10).
- **Vibrato, when the director places it, has the right kind.** On the long final notes of a phrase it
  starts half-way and is intensity-led:

  | | Rate | Pitch | Level (peak to peak) |
  |---|---|---|---|
  | Oboe A5 | 6.8 Hz | ±5.7 c | 2.05 dB |
  | English horn C5 | 6.8 Hz | ±2.5 c | 1.5 dB |
  | Bassoon A3 | 6.6 Hz | ±3.2 c | 1.7 dB |

  That is a double-reed breath vibrato, not a violinist's pitch vibrato.
- **The engineering is honest.** The oboe reed's gradual blade contact (`designs.cc:76-80, 134-142`), the
  English horn's reed scaled with its bore, and the published open-failure lists in `MANUAL.md` (Status
  tables) are what an instrument workshop would want to read.

### Objections

**The player (the oboist, with the Wiener Oboe player).**

1. **Dynamics are a fader, not a reed.** This is the headline.
   - On an isolated oboe Bb4, v10 → v127 runs from −61.5 to −28.8 dB, a 33 dB range. Over that range the
     centroid goes 2209 → 2108 Hz, and the share above 2 kHz goes −4.0 → −4.9 dB. The ff is slightly
     *darker* than the pp. v10 and v30 have the same spectrum, harmonic for harmonic.
   - The bassoon's A2 moves only 1258 → 1315 Hz (×1.05).
   - With volume lines off, v15 = v40 and v80 = v120 within 0.4 dB on every tested pitch of all three
     instruments.
   - The cause is in the code. The oboe's bite and soft-lip damping are off:
     `kDynOpen_`/`kDynDamp_` are 0 for "oboe" (`src/reedplayer.cc:51-52`, comment at `:33-35`, "Not yet
     the oboe"). Every key is also clamped to the note's calibrated window (`:224`, `:453`), and those
     windows are tiny. In `-cal`, oboe Bb3, C#4, D4 and C#6 play at dynamic 0.50 only; no oboe note goes
     below 0.30; no English horn note goes below 0.40; bassoon D4 plays at 0.50 only.
   - A real oboe's upper partials grow far faster than its fundamental from pp to ff. Brightness is how a
     listener hears dynamics at all (Meyer; Fletcher & Rossing *(to check)*).
2. **Attacks start flat and then snap into tune.**
   - Oboe Bb4 at v40: about −40 c for 0.2 s, then a jump to +10 c and settling.
   - English horn sounding F#5 at v15, v40 and v120: about 140 ms near −390 c (a wrong state), then the
     note.
   - Bassoon E3 ff: −28 c for 0.35 s, then a snap to 0 c. Bassoon D2 ff: 0.5 s of wobble between −50 and
     −150 c, then −15 to −20 c for the rest of the note.
   - The mechanism is documented: a reed's attack starts 50–100 c flat, and the ear waits
     (`earStart` 0.15 s for the oboe, `designs.cc:142`; `reedplayer.cc:84`). The oboe also has no
     skilled start (`prime` 0, where the English horn has 1e-4).
   - A professional's note is placed by the embouchure before the tongue leaves. A late 40-cent lift is
     what a listener calls a scoop.
3. **The compass stops short, and the excess is folded silently down an octave.** Measured −1200 c:
   - Oboe D6–A6. Orchestral parts reach D6–F6 regularly (Strauss, Mahler, Ravel *(to check)*).
   - English horn above written C#6.
   - The bassoon's whole tenor register, F#4–E5. *The Rite of Spring* opens on a bassoon C5 *(to check)*;
     *Boléro*'s bassoon solo and much of Mozart and Tchaikovsky sit there. The bassoon maker called this
     the single largest musical gap in the chapter.
4. **No vibrato by default except where the director puts it.** A 4 s mf oboe C5 had pitch sd 1.1 c and
   no 3–9 Hz modulation. The director said "too few notes to read" and added nothing.
   - In the French or modern international school, a long oboe note without vibrato is a choice, not the
     default.
   - The Viennese guest disagreed: in Vienna the plain tone *is* the default. Both agree that the school
     should be a per-piece decision, not an accident of how many notes the file has.
   - The placed rate of 6.6–6.8 Hz is at the fast end. Measured oboists cluster around 5–6 Hz
     *(to check)*. Within one held note the rate goes 4.8 → 6.8 Hz, which is a good sign of life.
5. **The low Bb cannot honk.** Oboe Bb3 is calibrated at the lips' limit (×0.50) and dynamic 0.50 only.
   On a real oboe the bottom fifth is easy to play loud and hard to play soft. Here it is neither.

**The builders (oboe/English-horn maker, Heckel-tradition bassoon maker).**

6. **The bassoon's main formant is too high.**
   - Pooled over Bb1–F3, the envelope peaks at 600–670 Hz. The 424–534 Hz bands are a trough 5–6 dB
     lower.
   - The textbook bassoon formant is 440–500 Hz (Meyer *(to check)*). It is the "bassoon vowel" (o/u),
     and the maker wants it back.
   - Only the lowest notes reach it, through harmonics 8–10. Candidates are the reed and bocal cavity
     (fr 1100 Hz, 1/Q 0.35) and the bocal's taper (2.82 → 3.76 → 8.5 mm over 355 mm).
7. **The oboe's main formant sits a little high.** The low register peaks at 1.35–1.7 kHz, against
   1.1–1.4 kHz often quoted *(to check)*. This fits the missing bell lip and bell vent hole: on a real
   oboe they shape low Bb/B and the 1 kHz region. Seven bore points cannot describe the reverse-taper
   throat of a real bell.
8. **No English-horn bulb.** `EnglishHorn.md` says so and measured the cost (400–630 Hz 4–6 dB low,
   2 kHz 3 dB high). The bulb is the English horn's name-giving colour.
9. **The bassoon at 24 kHz.** Its harmonics fall from −45 dB re peak at 6.8 kHz to −56 at 7.6, −71 at
   8.5 and −90 at 9.6 kHz. That is an anti-alias wall, not acoustics. The reed's buzz and the key noise
   of a close-miked bassoon live up there *(to check: level)*.
10. **The keywork is simplified.**
    - The bassoon's F#3–G#3 come from vents, not the half-hole. F#3, E4 and F4 sit +21, +28 and +43 c
      passive and are lipped in (`designs.cc:249, 259-260`).
    - The oboe's second octave is passively stretched (D5 +27, D#5 +16 c, `:119-120`).
    - A maker would put the vent positions right rather than ask the lips. Lips spent on tuning are lips
      not available for dynamics, which is objection 1 again.
11. **One national bassoon.** There is no French basson: narrower bore, different fingerings, a reedier,
    more vocal tone. There is no Heckel against Buffet choice for French repertoire (Ravel, Poulenc).

**The reed maker.**

12. **One reed, forever.**
    - Scrape, tip thickness, heart, the bassoon's wires and wear all decide response and dynamic range.
      The model has `meetAt`/`contact` on the oboe and English horn only. The bassoon's blades slam
      (meetAt 1, contact 0, `designs.cc:266`), the opposite of a well-wired reed's progressive closure.
    - The "flat state" that drives objection 2 is, per `EnglishHorn.md`, tied to the reed's air
      displacement. Its suggested fix, a cavity at the reed separate from blade compliance, is
      reed-making in physical terms.
    - Reed noise itself is plausible: the floor between harmonics is −20 dB at 2.3 kHz and −38 dB at
      1.2 kHz on bassoon Bb1 (`PJ_REEDNOISE` 0.02, `reed.cc:40`).

**The maintainer and tuner (the timpanist-acoustician leads here).**

13. **Wide slurs settle slowly or flat.**
    - Oboe A5 → E4: 251 ms. C4 → C6: 175 ms, ending +16 c. Bb3 → Bb4: 183 ms, ending −10 c.
    - English horn G4 → E3: 259 ms, ending −21 c.
    - Bassoon F3 → C2: 247 ms. Bb1 → Bb2: 179 ms, ending −14 c.
    - Several bassoon slur targets sit −7 to −10 c for their first 0.3 s.
14. **A level bump at the oboe's octave key.** C#5–D#5 play 3–5 dB above their neighbours in the v80
    scale (−27.8, −26.7, −27.0 against −30.5 and −31.2 dB). The orchestra's tuner noticed that a
    keytrend row fits the mean but not this step.
15. **v100 and v127 render identically** in a single-note file. The whole file is scaled by its median
    velocity (log: "velocities: median 127, scaled by 0.76"). That is fine for GM files, but surprising
    for a test.

**The contrast instruments (local-culture view, briefly).** On raw `-seq` mf notes:

- The **shehnai** is the brightest (centroid 3358 Hz, above 2 kHz −2.0 dB), as it should be.
- The **shawm** is barely brighter than the oboe (2244 against 2080 Hz). A Renaissance shawm is the loud
  outdoor double reed, and a wait-player would expect it far louder and brighter.
- The **duduk** comes out bright (2950 Hz) with its fundamental 16 dB under the strongest partial. An
  Armenian player would call that a zurna. The duduk is dark and fundamental-heavy, cylindrical, with a
  huge soft reed *(to check by its own samples)*.

### Ranked improvements (most audible first)

1. **Give the oboe and English horn their reed dynamics.** Turn on and tune the bite and soft-lip damping
   for the oboe (`reedplayer.cc:51-52`) once its slurs are re-practised. Widen the calibrated windows to
   at least 0.2–0.9 in the middle register and 0.4–1.0 at the bottom (a loud low Bb).
   *Verify:* isolated mid notes at v20 → v127 should show the share above 2 kHz rising by ≥6 dB and the
   centroid by ≥×1.3, with level from the reed rather than the gain table (`-seq` v15 against v120, now
   0 dB apart, should be ≥10 dB apart). `tools/reedcheck.py` should show no new register errors.
2. **Remove the flat-then-snap attack.** Give the oboe the bassoon's skilled start (`prime`). Let the lips
   pre-set from the calibration's attack map instead of waiting 0.15 s, and find the "flat state" cavity.
   *Verify:* pitch tracks every 10 ms of all notes × 4 velocities × tongued/accented, within ±15 c from
   40 ms on. The examples above are the regression set: oboe Bb4 v40, English horn F#5 v15, bassoon E3 and
   D2 v120.
3. **Build the missing compass.** Bassoon F#4–E5 (flick keys, half-hole, the tenor fingerings), oboe
   D6–F6 (A6 optional), English horn to written F6.
   *Verify:* `-cal` and the scale test print no "folded down" line, the top notes are within ±15 c, and
   *Rite of Spring* bars 1–3 render at written pitch.
4. **Move the bassoon formant to 440–500 Hz.** Use the bocal profile, the reed cavity and the reed
   resonance, re-fitted with `tools/design.py`.
   *Verify:* the pooled harmonic envelope over Bb1–F3 peaks in the 450–500 Hz bands and keeps the
   1.1–1.2 kHz secondary peak.
5. **Make vibrato a school choice.** Let the director choose French/modern (continuous, 5–6 Hz,
   intensity-led), Viennese (sparing) or Baroque (ornamental *flattement*-style) per piece, including
   short files.
   *Verify:* the 4 s long-note test shows 4.5–6.5 Hz modulation in the chosen school and none in the
   Viennese one; the rate drift stays.
6. **Wide-leap slurs under 60 ms.** Re-practise the octave-plus slurs (`src/slur_data.h`).
   *Verify:* the slur sequence above settles every interval within 60 ms and ±10 c.
7. **Add the oboe bell lip, bell vent and English-horn bulb.**
   *Verify:* `-imp` on low Bb/B against published impedance curves *(to check)*. The oboe's main peak
   should move toward 1.1–1.4 kHz; the English horn's 400–630 Hz should come up 4–6 dB.
8. **Render the bassoon at 36–48 kHz** (or band-extend its output).
   *Verify:* the envelope should fall smoothly to 10 kHz without a wall at 7.5 kHz, at an acceptable CPU
   cost.
9. **Bassoon reed contact (`meetAt`/`contact`) as on the oboe.**
   *Verify:* a smoother ff spectrum, no new unstable notes in `-cal`, and objection 2's D2 ff stable within
   0.1 s.
10. **The duduk and shawm characters.** Darken the duduk (fundamental within ~5 dB of the strongest
    partial *(to check)*) and make the shawm 6–10 dB louder and brighter than the oboe.
    *Verify:* the `-seq` contrast table above.
11. **Variants, for the culture-bearers:** Wiener Oboe, a two-key Baroque oboe at A=415 (it would serve
    Bach's oboe d'amore and da caccia parts better than oboe and English horn), the French basson and a
    contrabassoon.
    *Verify:* the same measurement set per variant, against recordings or sample libraries of each.

The panel's summary: within its compass, the model plays in tune, slurs quickly and keeps an even
colour, which is a real achievement for a waveguide reed. What makes an oboist, a bassoonist or a Viennese
listener recognise a *player* is still missing: colour that grows with loudness, the tenor bassoon, the
top of the oboe, and attacks that start on the note.


## Trumpet, horn, trombone, tuba and the brass section

*The panel, with four guests for this chapter: a German brass maker (rotary-valve trumpets,
double horns of the Alexander/Kruspe kind, bell flares), a trombone and tuba maker, a brass
repair technician, and a Vienna-born player of the Wiener Horn (single F horn). Nobody listened.
Everything below was measured on the frozen binary, played dry (`-room dry`) through `-play`
with the director off unless we say otherwise, at 48 kHz. Test files, scripts and renders are in
`/home/jyrki/claude-tmp/claude-1000/s/770024715096/scratchpad/review/brass/`.*

### How we measured

Dynamic ladders (one note per 2.1 s at velocities 20, 40, 64, 90, 110, 127; level, pitch,
centroid, energy above 2 kHz and harmonics 1–16 from 0.6 to 1.4 s after onset; the 10–90 % rise
and a 10 ms pitch track of the attack); slurred and tongued series at velocity 80 on the players'
own fingerings (time to settle within ±15 cents); chromatic runs over each compass at velocity 80
(0.30 s notes, 50 ms apart); `-scale`; long notes and a short phrase under the director. Literature
figures are from memory and marked *(to check)*.

### What convinces us

**The physics is the right physics.** This is not a sampler in disguise. Each instrument is a
one-dimensional bore with measured or fitted profiles (the trumpet and trombone after Bilbao &
Chick's measured instruments, `src/brass.cc:151` and `:237`), an outward-striking lip with a
second, inward mode (`src/horn.h:3-12`), valve loops as bores of their own that pass through a
real half-valve (`src/horn.cc:254-266`, `:268-338`), a moving trombone slide, a Levine–Schwinger bell load
corrected above ka ≈ 2 (`src/horn.cc:214-231`) and, for trumpet and trombone, the nonlinear
steepening of the wave in the bore itself (`src/horn.cc:50-57`). Our timpanist-acoustician: "the
textbook done honestly, its errata kept in the comments".

**Tuning.** At mezzo-forte the horn's `-scale` lies within −7 … +4 cents from F2 to F5, the
muted trumpet within −3 … +3, the tuba within −11 … +4 (its top fifth, E3–C4, 6–11 cents flat).
Held notes are steady: the horn's F4 held 5 s moves 0.3–0.9 cents peak to peak, its level 0.1 dB.
The trumpet's 1+3 and 1+2+3 slides are kicked by the ring finger (`src/horn.cc:300`), the tuba's
sharp combinations are replaced by the 4th valve as Everett's chart does (`src/brass.cc:430-434`),
and the trombone's high positions are shaded (`"3o+75"` for A♭4, `src/brass.cc:318`). The
repair technician: "Somebody here knows that 1-2-3 is sharp and that the 3rd slide moves."

**Lip slurs.** The horn's series F3 C4 F4 A4 C5 E♭5 F5, slurred up and down at velocity 80:
every slur crosses in 20–40 ms and is within ±15 cents 30–160 ms later (median ≈ 80 ms), no
wrong partial in 13 slurs. Tongued, the same notes settle in 0–90 ms. The Viennese horn player:
"a good player on a good day" *(to check against Bertsch's measurements of Viennese players)*.

**Spectral enrichment exists where the bore is narrow.** The horn's C5 from velocity 40 to 127:
the fundamental +11 dB, the 8th harmonic +51 dB (4.8 times the fundamental's growth; Benade's
weak-nonlinearity rule would give about n times, i.e. 8, before saturation *(to check)*). Energy
above 2 kHz rises from −43 dB to −15 dB of the total; at 127 the 2–4 kHz band holds −15 dB and
4–8 kHz −30 dB. That is a horn opening up. The muted trumpet's G5 grows its centroid from 1.13 to
1.56 kHz.

**Attacks get faster with level, as they should.** The horn's F4: 134 ms (10–90 %) at velocity
20, 71 ms at 64, 30 ms at 127; C5 180 → 50 → 42 ms. The tuba's B♭3 speaks in 9–18 ms, its F2 in
24–61 ms. Measured brass attacks run 20–40 ms for a loud trumpet, longer for horn and soft notes *(to
check: Luce & Clark 1967)*; the soft horn's slow bloom is idiomatic.

**The horn's hand and bell are thought about.** The hand narrows the last 110 mm of the bell
(`src/horn.cc:112-134`) with the main slide pushed in to compensate, and the bell turns from 60°
off the listener at pp to 5° at ff (`src/hornplayer.cc:90-97`). A horn is heard mostly by reflection, and the
model knows it.

**The section is dealt, not chorused.** `-brassvoice` with an orchestral B♭ chord (46 53 58 62 65
70) gives tp1/tp2 B♭4, horns F4 D4 D4 B♭3, trombones B♭3 F3 F3, tuba B♭2: every key sounded, the
tuba on the bottom, nothing moved by an octave. Each seat has its own cup, Q and brassiness
(`src/horn.cc:243-252`) and a stratified pitch offset of ±4 cents.

**The trumpet's ff is the best brass sound in the model.** G5 (sounding) from velocity 20 to
127: 31 dB in level, the centroid from 0.97 to 2.88 kHz (×3), energy above 2 kHz from −12.8 to
−3.9 dB of the total; harmonics 13–16 grow 60–67 dB while the fundamental grows 14 dB. G4: 29 dB,
centroid 0.69 → 1.33 kHz. That is the cuivré a trumpet has, and it comes from the bore's own
shock steepening, not from a filter. Attacks are crisp (G4 11–15 ms, G5 3–7 ms 10–90 %) and the
tuning stays within −4 … +6 cents at every velocity. In a chromatic run at velocity 80 every note
from E3 to C♯6 lies within ±12 cents; A-weighted level spans 22 dB from bottom to top, step rms
1.7 dB.

**The trombone opens up as a trombone does.** B♭3: 28 dB from velocity 20 to 127, centroid 374 Hz
→ 1.45 kHz (×3.9), energy above 2 kHz −41 → −7 dB, the 8th harmonic growing 4.5 times as fast as
the fundamental. B♭2: 24 dB, centroid 319 → 709 Hz. Its chromatic run C2–F5 holds every note within
±14 cents. Lip slurs in 1st position (B♭2 … A♭4) settle in 40–220 ms; tongued, 10–40 ms above F3.

### What a player would object to

1. **The horn under ff simply stops growing.** Horn F4: velocity 110 → 127 changes the level by
   −0.4 dB; C5: 0.0 dB; F3: +1.7 dB. From velocity 20 to 127 the horn spans 17–18 dB at F3 and F4
   and 22 dB at C5. A horn section in Bruckner or Mahler spans roughly 35–40 dB from pp to ff in
   the middle register *(to check: Meyer, "Acoustics and the Performance of Music")*. The code says
   why: past mezzo-forte "many notes of the horn and the tuba fold into a flat and a sharp branch
   of their slot and stop there" (MANUAL.md, Dynamics paragraph; `src/brass.cc:56-57`). Played
   outside the calibrated cap, `-inst horn -note 65 -dyn 0.9` sounds at 317.8 Hz, **164 cents
   flat**, while the cap keeps `-play` in tune by refusing the dynamics. The violinist: "a
   mezzo-forte with the brightness turned up."

2. **Wrong notes in a quick tongued passage on the horn.** In a chromatic run at velocity 80 (0.30
   s notes, 50 ms gaps), D4 and E♭4 (sounding) come out **−167 and −166 cents**, for the whole of
   the note. The same notes alone, or after a 0.4 s rest, are within −4 cents at every velocity
   from 40 to 120 (`review/brass/d4_horn.mid`, `d4slow_horn.mid`). The C♯4 → D4 step in quick
   tonguing puts the lips in the wrong slot.

3. **Vibrato on the horn.** With `-style romantic` the director puts a jaw vibrato on the horn's
   held F5 of ±17 cents at 4.7 Hz from half way. The code knows better (`src/hornplayer.cc:475`:
   "a horn player seldom uses it"; Vibrato.md table, row 61: "check") but applies the same depth as
   the trumpet. In the German and Viennese orchestral tradition the horn plays straight; the
   Viennese guest: "±17 cents on a horn in Brahms is a different country." A held note without the
   director has none, which is right.

4. **The tuba's ff is a louder mf.** Tuba B♭3 velocity 40 → 127: +29 dB in level (good), but energy
   above 2 kHz stays at −38 → −35 dB of the total and the 8th harmonic grows only 1.1 times as
   fast as the fundamental. At ff the 2–4 kHz band holds −35 dB, 4–8 kHz −52 dB. The steepening in
   the bore is on for trumpet and trombone only (`src/horn.cc:56`); the tuba uses the side chain
   with a small brassiness (`src/brass.cc:442`, B ≈ 0.36). Right for a wide cone in principle
   (Myers et al. 2010), but a German F or B♭ tuba at ff in Wagner rasps, and our tuba maker
   expects a visible 2–4 kHz lift.

5. **The tuba's low attacks wander.** B♭1 at velocities 20–64: the pitch sits +50 … +58 cents in
   the 100–200 ms window before it settles near 300 ms; at 90–127 it starts +75 … +83 cents. Our
   double bassist, who sits beside the tuba in Bruckner: "half a semitone of scoop on every low
   entry and I play sharp." A slurred tuba series C2 … C4 settles in 50–180 ms with
   ±50–100 cent excursions in between; the horn's equivalent is under 100 ms.

6. **The horn's lower octave is missing and folded.** The horn plays MIDI 41–77 (F2–F5). Asked
   for C2, D2 or E2, `-play` gives C3, D3 and E3 (measured +12 semitones), with no warning in
   the log. Fourth-horn parts in Beethoven 9, Wagner, Strauss and Mahler go to C2 and below *(to
   check the exact notes)*; the physical F horn reaches B1 on partial 2 with all valves, and
   pedal F1 is used. The model has the bore for it; the note table (`src/brass.cc:63`) stops.

7. **No stopped horn, no straight mute.** Gestopft (+) and con sordino are daily orchestral
   language. The research is written (`research/horns.md:401-412`: "hand position 0 = bells up …
   2 = stopped"; `research/mutes.md:35, 119`: the straight mute "is what con sordino means"), but
   GM 60 is a Harmon with stem out only (`src/brass.cc:215`). An orchestral file asking for
   a muted trumpet gets Miles Davis. The muted trumpet's G4 at
   every velocity has its fundamental as the strongest harmonic (centroid 470–525 Hz) and its
   harmonics 10–16 do not grow at all from 40 to 127 (−4 … +3 dB): darker at ff than at mf,
   relatively. A Harmon removes most of what lies under ~1 kHz *(to check: Ancell 1960;
   Backus 1976)*; here G4's fundamental leads by 8–10 dB.

8. **The horn's glissando (rip) is a jump.** A glide gesture from F3 to F5 (the second key much
   softer, overlapping, as the MANUAL describes a glide) crossed in under 20 ms with no partials
   in between, arriving 10 dB over the held F3 and then decaying 20 dB to the soft key's level
   (`review/brass/rip_horn.wav`). The rip Strauss and Mahler write is a run of partials over
   100–300 ms.

9. **The trombone's glissando takes the wrong positions.** A glide from F3 to B♭3 (overlap, the
   second key much softer) keeps F3 in 1st position on the 3rd partial, bends the lips up 2.0
   semitones in ~200 ms and then jumps 3 semitones to B♭3 (pitch track: 53.0 … 55.0, then 58.2).
   The textbook glissando is F3 in 6th position on the 4th partial, the slide travelling to 1st:
   one continuous line. B♭2 → F3 does the same (bend 2.7 semitones, jump). The slide model can
   do it; the player does not choose a glissando fingering (`src/brass.cc:285-327`, the note
   table's standard positions).

10. **The trombone's low register is 25 dB under its middle.** At velocity 80, C2–E♭2 measure −56
    … −58 dBA against −31 dBA at F3–C4; F5, the top, falls 9.4 dB under E5 with half the
    centroid. The project knows the first (weaknesses.md, 10.1: "the trombone 36 dB louder at C4
    than at C2"); the low-lip change of 2026-12-04 gained 5–7 dB there, but a bass trombone line
    in Brahms 1 or a pedal B♭1 will still disappear.

11. **The brass section's ff is quieter than its mf.** GM 62, B♭3 alone, velocity 90 → 127: −21.9
    → −28.0 dB, the same in descending order (−22.1 → −27.2), so it is not a gain left over from
    the previous note. With an orchestral six-note B♭ chord (`PJ_BRASS_MODE=orchestral`): velocity
    40 −28.3 dB, 80 −20.3, 120 −24.8; pp to ff spans 3.5 dB and the centroid moves 378 → 479 Hz.
    The section's chorale cannot crescendo. With `PJ_BRASS_SHOW=1` the B♭3 is played by two
    trombone seats in unison (the part, alone in the file, read as "pop"); the solo trombone on
    the same note rises −26.8 → −20.2 dB over the same velocities. The difference: a seat plays
    with plain lips and no ff form (`src/lipcontact.h:105`, `inst.plainLips ? nullptr`), so the
    lips that the solo player keeps in their slot at ff fold in the section.

12. **The trumpet vibrato in Romantic style**: ±18 cents at 5.0 Hz on a held C6 under the
    director (`-style romantic`). Fine for Puccini; too much for Bruckner, where the German
    trumpeter plays straight.

### What an instrument builder would object to

- **The orchestra's instruments are American.** The trumpet is a piston B♭ (Smith-Watkins,
  `src/brass.cc:151`), the tuba a front-action piston CC (`:430`), the trombone a large-bore
  American tenor with a Denis Wick 5AL (`:237`), the section seated "US seating"
  (`src/brasssect.cc:46-47`). The German brass maker: a German orchestra plays rotary C and B♭
  trumpets (Heckel-style bore, larger and later-flaring bell, a "Kranz"), German trombones with
  narrower bell throats and a darker spectrum, F or B♭ rotary tubas; the horns are double F/B♭
  (Kruspe or Alexander 103, bore ≈ 11.9–12 mm, bell ≈ 310 mm *(to check)*). None is there.
- **The horn is a single F horn, three valves, 11.6 mm** (`src/brass.cc:10-36`). That pleased
  our Viennese guest more than anyone: it is close to his instrument. But a Wiener Horn has a
  narrower bore (≈ 10.8 mm *(to check)*), double-piston (Pumpen-) valves and a long leadpipe
  ("Krummbogen") and is played without a B♭ side; the Berlin section plays double horns and takes
  the top octave on B♭. On a single F the top is played on partials 12–16, a
  semitone apart (`src/brass.cc:103-106`), and is fragile; the model's top is flawless (E5 −1 c,
  F5 0 c, settled within 80 ms).
- **The horn's level climbs 27 dB from F2 to E5 at one dynamics in the raw model** (`-scale`: rms
  0.010 → 0.227). The key rows level it in `-play`: our chromatic run at velocity 80 spans 15.3 dB
  A-weighted, step rms 1.4 dB, largest step 3.1 dB. Fine, but the evenness is a table, not the
  instrument; the tuba's run spans 25.8 dBA (E1 −52.7, the top −27).
- **Model rates.** Horn and trombone run at 32 kHz, the tuba at 20 kHz (`src/brass.cc:544-551`):
  the tuba's ff has nothing above 10 kHz (−98 dB re total), the tongue's noise included.
- **No wall vibration.** Bell lacquer, thickness and annealing are a large part of how a maker
  talks about a horn (Kausel, Moore et al. measured ±1–3 dB effects *(to check)*). Not modelled.

### What a maintainer would object to

- **A seed built by hand.** `Horn::vary` seeds with `familySeed((uint64_t(0x5eed) << 32) | seat,
  Stream::kBrassBuildSeat, seat)` (`src/horn.cc:244`). The project's own rule forbids a
  hand-composed `(tag << 32) | s`; the stream already has its entry, so the shift is redundant
  at best and a collision risk at worst. Run `tools/seedaudit.py` over a section render.
- **The repair technician's list** has no counterpart in the model, which is a choice, not a
  fault: no valve leak (a worn rotary valve's port is never part-open when "up"), no water in the
  leadpipe, no valve or slide noise beyond the acoustic half-valve (the tuba's valve transients
  were 18–20 dB over the new note at 2–16 kHz before the stroke was slowed, `src/horn.cc:85-93`).
- **Knob density.** `src/hornplayer.cc` carries dozens of per-instrument `PJ_*` fixes (soft lips,
  breath fixes, reseat, start floor, jaw down, lip curve); many work around the horn's and tuba's
  loud-side fold. Mend the fold and several can go.

### What a local musician would object to

- **The Viennese horn player**: no vibrato in the Austro-German style; the slurs are "glued" as
  they should be; without gestopft and the low octave most of the repertoire cannot be played. He
  would rather the bell did not turn to the audience at ff: in the Musikverein the sound comes
  off the back wall.
- **The Hungarian double bassist** (village string bands, no brass in them): what matters to him
  is the tuba under his line, its scoop at low entries (finding 5) and the trombone's quiet low
  register (finding 10).
- **The Seoul-born cellist (studio ear)**: the dry horn F4 held 5 s is 0.1 dB and under one cent
  steady; players wander by a few cents and tenths of a dB *(to check)*, and the tuba (±2–5 c)
  sounds more alive than the horn. She asks for the seating to be a choice: the European layout
  puts the horns left and back, trumpets and trombones together on the right.

### Ranked improvements (most audible first)

1. **Give the section's seats a loud side** (finding 11). Either the solo ff form on the seats
   (calibrated per seat) or a cap that keeps a seat at the loudest dynamics its plain lips hold.
   *Verify*: `dyn_section_58.mid` and `section_chords.mid` with `PJ_BRASS_MODE=orchestral`: level
   monotone in velocity, ≥ 20 dB from 20 to 127, the chord's centroid ×1.5 or more from 40 to 120.
2. **Mend the horn's quick tongued notes** (finding 2). Find why C♯4 → D4 → E♭4 with 50 ms gaps
   lands 166 cents flat (the start out of a sounding note: the practised start, the quiet restart
   `PJ_BRASS_QUIET` that the trombone has and the horn does not, or the slot's flat branch).
   *Verify*: `chrom_horn.mid` at velocities 40, 80 and 110, every note within ±20 cents; add the
   run to `tools/test.py`.
3. **The horn's and tuba's ff** (finding 1, 4). The fold past mezzo-forte is the largest
   remaining gap between the horn and a real one. Try the trumpet's route (the bore's own
   steepening, `PJ_BRASS_NL=1`, plus the lips' contact) on horn and tuba, and the lips' mass and
   width growing with level as the trombone's low lips do. *Verify*: horn F4 and C5 ≥ 28 dB from
   velocity 20 to 127, monotone; `-inst horn -note 65 -dyn 0.9` within ±15 cents; tuba B♭3 at 127
   with the 2–4 kHz band at −25 dB or above (now −35).
4. **Vibrato by school and instrument** (findings 3, 12). In the Austro-German and Viennese styles
   no vibrato on horn, trumpet and trombone unless the file asks (CC1); the French and Russian
   schools and jazz keep theirs. *Verify*: `phrase_horn_65.mid` and `phrase_trumpet_72.mid` with
   `-style romantic`: held-note pitch peak-to-peak ≤ 4 cents.
5. **Stopped horn and the straight mute** (finding 7), from the research already written
   (`research/horns.md:401-412`, `research/mutes.md:119`): a hand position 0–2 by a controller,
   and a straight mute as GM 60's orchestral variant (Harmon kept for jazz, chosen by the style).
   *Verify*: stopped horn on F4 played at the fingering a semitone lower lands within ±15 cents,
   with a spectral peak at 2–5 kHz and 10 dB or more less under 500 Hz; straight-muted trumpet
   loses 10–20 dB under 1 kHz against the open one at the same velocity *(to check the targets
   against Backus 1976)*.
6. **The horn's lower octave** (finding 6): the note table down to B1 (partial 2, all valves) and
   pedal F1, with the same calibration. *Verify*: `low_horn.mid` sounds C2, D2, E2 at pitch
   (±15 cents), and the log names any key that is still folded.
7. **The tuba's low entries** (finding 5). *Verify*: `dyn_tuba_34.mid`: the B♭1 within ±20 cents
   from 100 ms after the onset at every velocity (now +50 … +83).
8. **The trombone's glissando chooses its positions** (finding 9): a glide keeps one partial and
   moves the slide wherever it can (F3 in 6th to B♭3 in 1st). *Verify*: `gliss_trombone.mid`'s
   pitch track monotone with no step over 0.5 semitone per 25 ms.
9. **The trombone's low register and top** (finding 10). *Verify*: chromatic run at velocity 80,
   C2–E2 within 12 dBA of F3–C4 (now 25), F5 within 3 dB of E5.
10. **The horn's rip** (finding 8): a glide on the horn that walks the partials over 100–300 ms
    without the 10 dB arrival spike. *Verify*: `rip_horn.mid`'s pitch track passes partials 9–15.
11. **German instruments as variants**: a rotary B♭/C trumpet, a double F/B♭ horn (the research
    plans the thumb valve, `research/horns.md:349`), an F tuba, and a European seating, chosen by
    the director for a German or Austrian file. *Verify*: by a maker's input impedance (peaks 2–12
    within 10 cents of a measured instrument) before anybody listens.
12. **A little life in a held note**: a few cents and a few tenths of a dB of wander on the horn
    and trumpet (the horn's F4 now moves 0.3–0.9 cents and 0.1 dB in 5 s). *Verify*: held-note
    pitch sd 1.5–4 cents, level sd 0.2–0.5 dB *(targets to check against recordings)*.
13. **Housekeeping**: `src/horn.cc:244`'s seed through `streamSeed`, with a `tools/seedaudit.py` run
    over an orchestral section render.


## Timpani, percussion and keyboards

*Chapter led by the principal timpanist (doctorate in musical acoustics), with the Konzertmeisterin, the
oboist (Paris/Vienna, period practice), the double bassist and the cellist. Guests: a Dresden timpani
maker, a cymbal smith of the Istanbul hammering tradition, a piano and celesta technician, and a bell
founder.*

**How we worked.** We could not listen, so we measured. Every figure below comes from the frozen binary
(`review/pj`). We rendered short MIDI files with `-play … -room dry -director off` at 48 kHz, with
`PJ_PLAY_VELMEDIAN=127` set so that a file of only loud strokes is not scaled down (see the maintainer
section). We analysed the renders with numpy/scipy: peak-picked spectra, band-filtered T60 fits,
Hilbert instantaneous frequency, energy-decay curves (EDC) and spectral centroids. The scripts and WAVs
are in `review/perc/`. We note published values from memory as "(to check)" unless the project's own
research notes quote them.

---

### 1. What convinces

**Timpani: the partial series is right.** This is what separates a kettledrum from a tom, and it
holds on every drum. Measured (1,1)-normalised peaks, 0.15–1.15 s after the stroke:

| key | (2,1) | (3,1) | (4,1) | (5,1) | (6,1) |
|---|---|---|---|---|---|
| E2 (32") | 1.504 | 1.983 | 2.444 | 2.903 | — |
| A2 (29") | 1.499 | 1.983 | 2.435 | 2.903 | 3.372 |
| D3 (26") | 1.497 | 1.979 | 2.440 | 2.896 | 3.372 |
| C4 (20") | 1.500 | 1.980 | 2.438 | 2.896 | 3.371 |

The published values for kettle-loaded heads are 1 : 1.50 : 1.98 : 2.44 : 2.94 (Fletcher & Rossing
ch. 18, to check). The model matches them within 0.5 %. The (0,1) "thump" sits apart at 0.77–0.86 f₁₁
and decays in 0.3 s. That is the detail §12.9 of `research/timpani.md` asks for, and it is present.

**Timpani decays follow the measured literature.** These are band T60s of the (1,1), (2,1) and (3,1):

| key | (1,1) | (2,1) | (3,1) |
|---|---|---|---|
| E2 | 3.6 s | 3.9 | 9.7 |
| A2 | 2.6 | 6.7 | 7.5 |
| C3 | 1.6 | 4.1 | 4.7 |
| D3 | 1.8 | 3.5 | 4.6 |
| G3 | 0.71 | 1.6 | 2.3 |
| C4 | 0.68 | 0.86 | 1.3 |

Christian et al.'s 26" Mylar drum (2.3/3.7/4.6 s at 145 Hz, 0.8/1.7/2.7 s at 172 Hz) and Fleischer's
Kolberg data are quoted in `research/timpani.md` §3.1. The model follows them closely. On the low
drums the main tone dies before the fifth and the octave, as it should.

**Dynamics are physical, not just gain.** From velocity 20 to 127 the peak level rises 28 dB (E2),
28 dB (A2) and 33 dB (A3). Energy above 800 Hz in the first 80 ms grows relative to the whole by
+7 dB (E2), +14 dB (A2) and +22 dB (A3). The head stretches: the (2,1) in the window 0.1–0.2 s is
+1 c at v20 and +51 c at v127 on E2, +14 c on A2, and 0 c on A3. That matches the project's own estimate
(+25 c at normal tension, +60 c at low tension, §5.1) and the lore that a loose head goes sharp when
loud.

**Pedal glissando works.** With the pitch bend swept to +2 semitones over one second, the ringing
(2,1) of an A2 tracked +0.06 → +0.51 → +0.95 → +1.45 → +2.01 semitones at 0.45/0.7/0.95/1.2/1.6 s,
with no steps. Our timpanist was delighted: few synthesizers glide a ringing head at all.

**Mallet bars are tuned the way builders tune them.**
- **Xylophone.** The second mode sits at 3.000× (C5 to C6) and the next near 6.0×: the classic
  twelfth tuning (Rossing, to check).
- **Glockenspiel.** 1 : 2.73 : 5.28 at G5 and 1 : 2.71 : 5.16 at G6. These are free-bar ratios
  (ideal 2.76, 5.40) lowered by shear and rotary inertia, as on a real thick bar.
- **Fundamental decays fall smoothly by register.** Glockenspiel 7.0 s (G5), 5.3 s (C6), 3.5 s (G6),
  2.6 s (C7), 1.75 s (G7), 1.2 s (C8). Xylophone about 0.5 s across C5–A6. The xylophone's octave
  shift of out-of-range F3 up to F4 is idiomatic.

**The bells please the bell founder.** Below C4 the tubular-bell program plays a church bell. At C3
its partials relative to the prime are: hum 0.501, prime 1.000, tierce 1.206, quint 1.50, nominal 2.001,
superquint 3.01, octave nominal 4.17. That is the true-harmonic minor-third profile of a well-tuned
bell (upper octave slightly sharp, as on real bells). Over time the balance moves correctly. At the
strike the nominal leads (hum −32 dB, prime −26 dB below it). At 2 s the hum and prime are within
5–8 dB of it. The tubes from C4 to G5 carry modes at 2.00 : 2.96 : 4.07–4.11 × the strike note: the
2 : 3 : 4 set that makes the ear supply the missing pitch, with the top partial a little sharp as on
real chimes.

**The cymbals have a bloom.** On the Orchestra kit's concert cymbals (keys 57 and 59), the centroid
0.5 s after the stroke rises with velocity from 2.5 to 5.9 kHz (57) and from 2.8 to 7.3 kHz (59). That
is the energy cascade a smith listens for. Tails reach −40 dB on the EDC at 3.7–5.4 s, which respects
the "crash ~7 s" rule.

**The grand piano's stretch is a concert tuner's.** We measured the first partial against equal
temperament at velocity 80: A0 −19.6 c, A1 −7.9, A2 −7.9, A3 −2.2, A4 +1.4, A5 +4.0, A6 +11.9,
E7 +18.5, C8 +39.6. The documented curve is −22.8 c to +40.1 c (MANUAL.md:1289). The fitted B is
about 0.9·10⁻⁴ at A0 and 2.2·10⁻⁴ at A3. In its orchestral role (a piano doubling basses or celesta
lines) our technician had no objection to the tuning.

---

### 2. Objections

#### The player (timpanist, percussionists)

1. **The Orchestra kit's bass drum is a 22" big-band kick.** `src/drumkit.cc:736` sends GM2
   Orchestra-kit key 36 to `jazz-kick-22`. The real 34" gran cassa only plays with
   `PJ_ORCH_KICK=1` (drumkit.cc:734). The difference is measured, not a matter of taste:

   | | default | PJ_ORCH_KICK=1 |
   |---|---|---|
   | level at 0.5 s | −46 to −51 dB | −7 dB |
   | level at 1.0 s | −93 dB | −13 dB |
   | lowest peak | 55 Hz | 45 Hz |

   A Mahler or Verdi bass drum stroke is a long boom. Ours is gone in half a second. The comment says
   this was the owner's choice by ear. We respectfully ask for it to be heard again, with the gran
   cassa damped by note length (the hand on the head) rather than swapped for a kit drum. The same
   fallback is used for "an orchestra" detected by `chooseKick` (drumkit.cc:739–740).

2. **The tubular bells have almost no dynamic range.** From v20 to v127 the C5 peak rises only
   **11.8 dB** (−27.6 → −15.8 dB). The xylophone and glockenspiel rise 19 dB and the timpani 28–33 dB.
   A chime part marked ppp under strings, then fff in the 1812, cannot be played. Brightness rises a
   little (centroid 1.9 → 2.1 kHz), but a rawhide hammer's range is far greater.

3. **The glockenspiel's attack is the 5th partial, not the note.**
   - At G5, in the first 150 ms, the 5.28× partial (4.1 kHz) is **20 dB above the fundamental**.
     It decays with T60 0.86 s against 7 s, so the note only takes over after about 0.3 s.
   - At C6 the C6 spectral centroid (first 50 ms) stays at 5.27–5.39 kHz from v20 to v127, with no
     colour change.
   - The xylophone is the same: centroid 1071 → 1120 Hz, and its tuned 3rd partial is 18–32 dB under
     the fundamental at C5–C6 (to check: with hard mallets players expect the twelfth within about
     10 dB).

   Brass mallets against plastic or rubber, and harder playing, should change the colour, not only
   the level.

4. **Timpani drum choice and upper decays.** Each drum takes a fixed window (`src/timpani.cc:22–23`):
   32" C2–G#2, 29" A2–C#3, 26" D3–F#3, 23" G3–Bb3, 20" B3–E4. The tops F#3 (26"), Bb3 (23") and
   C#4–E4 (20") lie above the published tops (F3, A3, C4: the table in research/timpani.md §1.1). A
   player would take F3 on the 23", in the middle of its range.
   - **The decay drops sharply within one drum.** The main-tone law is
     `tMain = max(0.6, 1/(0.25+0.83 (ka)^8))` (timpani.cc:103). The project's own note says not to use
     it beyond ka = 1.05. As used, the (1,1) falls from 1.76 s at D3 to 0.66 s at F3 on the same
     drum, and every key from F3 to D4 sits on the 0.6 s floor (measured 0.65–0.71 s).
   - **The (1,2) decay is a fixed 1.2 s** (timpani.cc:129). Christian's table gives 2.5 s at 145 Hz
     but 0.5 s at 172 Hz.
   - **Result at the top of the range.** At C4 and D4, 0.15–1.15 s after the stroke, the (1,2) at
     2.05 f₁₁ is the strongest component. It sits 29–31 dB above the (1,1) and 3.5 % away from the
     octave (1.98), which makes a 15–20 Hz roughness. The high drums will sound clangy rather than
     "short and dry" (§12.9 item 3).

5. **The suspended and clash cymbals and the tam-tam are missing.**
   - **Clash cymbals and suspended cymbal.** Keys 57 and 59 are the kit's 16" and 18" thin crashes
     struck with the stick's shoulder (`cymbal.h`). There is no pair clash (piatti a2), no
     suspended-cymbal roll with yarn mallets, and no choke after a clash.
   - **No tam-tam.** We searched `src/` for tam-tam and gong; only effects and singing notes refer to
     gongs. This rules out the end of Tchaikovsky 6/i and Mahler 2, and much of the repertoire after
     1900.

6. **The triangle is short and has one voice.** The open triangle (key 81) reaches −40 dB at 1.55 s
   (T60 about 2.3 s). Its tuning came from a GM recording that `research/triangle_cowbell.md` itself
   calls "cut, so a real triangle rings longer". There is no roll between two sides, no size choice,
   and no muted-by-degree playing.

7. **The snare is a kit snare.** The orchestral key 38 plays `stick-snare`. It is −52 dB 0.1 s after
   the stroke. The wires are only −20 to −23 dB of the energy (above 2 kHz) and the strongest
   component is 234 Hz. A concert snare (14 × 6.5", gut or cable) buzzes longer and brighter (to
   check against a recording). The orchestral closed roll is only reachable through GS key 25 or
   XG key 29 (drumkit.cc:134–135), not on the GM2 Orchestra kit.

8. **Retuning between notes takes no time.** A key on a drum tuned elsewhere retunes it at once
   (`timpani.h:35`). A timpanist needs a beat or two to re-pedal and check. A part that changes pitch
   on one drum in a sixteenth note should move to another drum or glide audibly.

#### The builder (Dresden timpani maker; Istanbul cymbal smith)

9. **No calf or goat heads.** The model has only Mylar (`timpani.cc:18`, σ = 0.26 kg/m²). The
   project's research already holds the facts:
   - calf: "all pitched modes 2–3 s whatever the tuning", more even across the partials, fewer beats
     (research/timpani.md:151–168 and §12.3);
   - Vienna plays goat.

   For a German or Austrian orchestra and for period practice this is the missing voice. The oboist
   adds that HIP Beethoven needs small calf kettles with wooden or leather-covered sticks. There is no
   choice of mallet hardness at all: the felt is 28 g, with one pair of hands.

10. **The cymbal smith** accepts the plate model and the hammered-pair splitting (`cymbal.h:8`). He
    asks for an orchestral pair (18–20" medium, "Viennese" weight) distinct from the jazz crashes, and
    for a lathed/unlathed choice. He notes that the owner already rejected ratio-tuned partials, and
    he agrees.

11. **The carillon top lacks a nominal-led strike.** Above G5 the bells are carillon bells. At G6 the
    hum and prime are already 13 dB above the nominal at the strike, and 34 dB above it after 2 s. In
    a small bell the nominal and superquint carry the strike, and the hum is the long tail (to check
    with a recording). As modelled, the high bells sound like a sine an octave low.

#### The maintainer (tuner, technician, code)

12. **The celesta rings longer than its own design.** `research/celesta.md:245` targets heard decays
    of 8 / 5 / 3 / 1.5 s at C4 / C5 / C6 / C7. We measured fundamental T60 with the key held at
    10.9 / 9.0 / 6.0 / 3.0 s, which is 1.4–2× longer. The overtones are 32–60 dB under the
    fundamental, so this is a nearly pure sine with a piano-like tail. Our technician would voice the
    box coupling up (more energy into the resonator) rather than shorten the plates. Velocity changes
    brightness only at 127 (centroid 539 → 872 Hz from v100 to v127): a step, not a curve.

13. **Sympathetic ringing between kettles is not modelled.** Each `Kettle` is independent (no coupling
    in timpani.cc). The research notes explain why it matters (§5.2): tonic and dominant tunings are
    exactly the ones that ring together. Players muffle drums they are not using for this reason.

14. **Code hygiene against the project's own rules.**
    - **Hand-composed seed.** `src/timpani.h:138` and `:152` seed with `(uint64_t(7151) << 32) | s`.
      That is exactly the hand-composed `(tag << 32) | s` that CLAUDE.md forbids. It should be
      `streamSeed(Stream::k…, instance)` with an entry in `src/streams.h`.
    - **Comments that contradict the defaults.** `timpani.h:169` says `PJ_TIMP_BEND` is "off: not yet
      heard", but `timpani.cc:498` defaults it to 1. `cymbal.h:32` says `PJ_CYM_NL` is "off", but
      `cymbal.cc:159` defaults it to 1.
    - **Wrong pitch in single-note mode.** `pj -inst timpani -note 48` reports "played 64.9 Hz
      (−1214 cents)": the `-note` pitch check locks onto the (0,1) thump. Anyone testing the
      timpani outside `-play` is misled.

15. **Velocity rescaling hides the loudest strokes.** `-play` scales any file whose median velocity is
    over 96 (`src/midifile.cc:1796`). A timpani or bass-drum part written mostly ff therefore never
    reaches the top of the velocity table. In our first sweep v96 to v127 all came out identical. This
    is defensible for hot sequencer files, but a percussion part with a high median is often genuinely
    loud. Consider computing the median per channel, or excluding channel 10 and GM 48.

#### The local-culture musicians

16. **The Konzertmeisterin and the cellist** found the timpani the most "German" thing in the chapter:
    the fifth and octave humming after the main tone, and the hand damping after 0.22 s
    (`timpani.h:35–37`). They ask that the damping follow the written note length more finely
    (Brahms's dotted half notes against secco quarter notes).
17. **The double bassist** notes that the two hands roll "pu-po" by design (timpani.h:28: the strong
    hand harder ×1.3 against ×0.77). In a held roll, strokes in the 1–6 kHz band alternate by about
    7–10 dB. This is the owner's explicit wish and it reads as alive. A Viennese timpanist would still
    hide the second hand in a pp roll, so the hand difference could scale down with the dynamic.
18. **The bell founder** is moved that church bells exist at all. The tubular-bell program below C4 is
    a church bell, but an orchestral chime part written at C3/G3 (Berlioz's *Fantastique*) is in
    practice played on tubes or plates an octave up. The program should do that for orchestral files,
    and keep the church bell for a "campane" or solo context.

---

### 3. Ranked improvements (most audible first)

| # | Change | Where | How to verify |
|---|---|---|---|
| 1 | Make the gran cassa the Orchestra kit's and the detected orchestra's bass drum, damped by the note's length (hand on the head) instead of replaced by a 22" kick | drumkit.cc:734–740 | EDC of key 36, ch 10, program 48: −20 dB about 1.5 s for an open stroke; short notes damped within 0.2 s after note-off; owner A/B in a Verdi Requiem *Dies irae* excerpt |
| 2 | Tubular-bell dynamic range: hammer speed or mass table so that v20→v127 gives about 30 dB | bars design for tubular-bells (barsinst.cc / designs) | velocity sweep at C5: peak range ≥ 28 dB, centroid rising monotonically |
| 3 | Mallet hardness by velocity (and a mallet choice) on glockenspiel and xylophone; re-balance the glockenspiel's 5.3× partial at the strike (strike point, mallet contact time) | bars.h mallet/K/p per design | G5: 5.3× partial ≤ +6 dB over the fundamental in the first 150 ms; centroid v20→v127 rises ≥ 30 %; compare against a recording |
| 4 | Timpani drum windows with overlap, choosing the drum where the note is in the middle to upper part of its range (F3 on the 23", nothing above C4 on the 20" except by request); replace the (1,1) law beyond ka = 1.05 with a gentler extrapolation, and make the (1,2) T60 follow the tuning (2.5 s → 0.5 s, 145 → 172 Hz) | timpani.cc:22–23, 103, 124, 129 | per-key T60 table: no step over 1.5× between adjacent semitones; at C4 the (1,1)+(2,1) energy ≥ the (1,2)'s in 0.15–1.15 s |
| 5 | A calf (and goat) head option: lower tension for the same pitch, more even and shorter decays (2–3 s), more film loss in the high modes; period kettles with wooden or leather sticks | timpani.cc:18, retune(); timpani.md §12.3 | A2 and D3: (1,1), (2,1), (3,1) T60 all within 2–3 s; listening A/B Mylar against calf in Beethoven 7/iv |
| 6 | Tam-tam on the plate engine with von Kármán stretching (delayed bloom, upward cascade over about 1 s), and a clash-cymbal pair plus a suspended cymbal with yarn-mallet roll | cymbal.cc plate + nlCore | tam-tam: band energy above 2 kHz peaking 0.3–1 s after the stroke, not at it; T60 over 20 s at low bands |
| 7 | Triangle T60 from a measured uncut triangle (to check: several seconds through 1–6 kHz), a roll in the corner, two sizes | metalperc.cc; triangle_cowbell.md | open key 81: EDC −40 dB later than 4 s; roll at 15–20 alternations/s evened to ±2 dB |
| 8 | A concert snare (deeper shell, gut or cable wires, longer buzz) for the Orchestra kit, with a held closed roll on a GM2 key | sticksnare/snare specs; drumkit.cc:102–112 | buzz level at 0.1 s better than −35 dB; > 2 kHz share at least −12 dB; roll evenness ±1.5 dB |
| 9 | Celesta box coupling up to meet the design's own 8 / 5 / 3 / 1.5 s; a smooth hammer-felt brightness curve | celesta design (research/celesta.md §4.3) | held-key T60 at C4…C7 within ±25 % of the targets; centroid monotonic from v20 to v127 |
| 10 | Carillon bells: the nominal leading at the strike, the hum as the tail | tubular-bells design above G5 | G6: nominal ≥ hum at 0–0.1 s; hum leads after about 2 s |
| 11 | Sympathetic coupling between kettles (a weak air or stand coupling between drums' (m,1) modes), with muffling of drums not in use | TimpaniModel::sample | strike A2 with D3 tuned on the next drum: D3's (1,1) rises 30–40 dB under A2's (2,1); off when muffled |
| 12 | Hygiene: `streamSeed` for the timpanist, fix the two comments that contradict their defaults, the `-note` pitch check for timpani, and a per-channel velocity median | timpani.h:138/152/169, cymbal.h:32, midifile.cc:1796 | `make seedaudit && tools/seedaudit.py --programs …` clean; `-note 48` reports about 131 Hz |

**Bottom line.** The timpani are the best-researched instrument in this chapter, and the measurements
back it: true kettle ratios, literature decays, a stretching head and a real pedal glide. The weak
places are elsewhere:
- an orchestra whose bass drum is a big-band kick;
- chimes with no dynamic range;
- a glockenspiel whose attack is its 5th partial;
- no tam-tam;
- one head material.

Each is a measurable fix.


## The orchestra together

*The panel: the Konzertmeisterin, the oboist (Paris/Vienna, HIP), the principal timpanist (Dr. in acoustics), the
Hungarian double bassist, the Seoul/New York cellist. Guests for this chapter: a conductor's assistant, a Tonmeister and
room acoustician, the orchestra librarian, and a player born into the German orchestral tradition.*

We could not listen, so we measured. All renders used the frozen binary (`review/pj`), 48 kHz stereo. The test
material was:

- **A synthetic orchestra file.** Thirteen parts: flute, oboe, clarinet, bassoon, horn, trumpet, trombone, timpani,
  Violin I, Violin II, viola, cello, contrabass. It plays three held chords (C, G7, C at velocity 80), eight staccato
  tutti quarters at velocity 90, a final chord at 96, and one short velocity-110 chord followed by silence, all at
  80/min. We rendered it tutti, tutti with `-director off`, and each part alone with `-only N`. With `-only` the score
  is still read from every part, so each solo has the same reading as the tutti.
- **Beethoven op. 18/1, i.** The first 15 s, quartet and each part alone.
- **The Christmas Oratorio, Part I** (`bwv0248a.mid`), first 20 s.
- **A Lucarelli "Symphony no. 1 in C"** MIDI file, first 20 s.

Scripts and logs are in `review/orchestra/`. Facts from memory that we have not checked are marked "(to check)".

### What is convincing

**The hall is right in size and decay.**
- `concert` is 18 000 m³, RT 2.0 s, microphones 8 m out (`src/room.cc:25`).
- Schroeder integration of the tutti's last short chord gives T20 of 1.81 / 1.97 / 2.18 / 2.20 / 1.85 / 1.66 s at
  125 Hz … 4 kHz, with EDT 1.5–1.9 s.
- That is a symphony hall's curve: a slight bass rise and a falling top. It is in the range usually quoted for the
  Philharmonie (about 1.9–2.1 s occupied, to check) and the Musikverein (about 2.0 s, to check).
- A flute staccato alone gives a T20 of 1.6 s at mid frequencies and 2.1 s at 125 Hz. Its bass ratio of about 1.3 is
  the classic "warm" target.
- The program puts a piece with timpani into this hall by itself (`src/midifile.cc:6876`, `:6912`; log line
  "(timpani: in the concert hall)").

**The parts agree on the harmony in tutti.** A held tone's pitch differs between solo and tutti, measured on 1.8 s
windows with 0.01 Hz resolution:

| Chord tone | Alone (vs. equal temperament at 440) | In tutti |
|---|---|---|
| E4 (Violin II), third of C | +0.3 c | −10.9 c (bar 1), −12.1 c (bar 3) |
| E5 (oboe) | +0.1 c | −11.7 c, −11.5 c |
| F3/F5, seventh of G7 | −4 c (trombone alone) | −18.6 / −18.7 c |
| B3, leading tone (third of G7) | −0.4 c (viola) | −9.7 c |

- So the players tune by ear to the band. The major third moves most of the way to 5/4 (−13.7 c), and the seventh
  sinks.
- This is what a good wind section does in a chorale. It is the `Ensemble` adaptive-just solve plus the winds' ear
  (`src/ensemble.h:24-56`).
- The timpanist notes that the fifth is less clean. G3 (viola and trombone) is +14.6 c in bar 1 against a C3 at +4.7 c,
  a fifth 10 c wide where pure is +2 c. By bar 3 it has settled to +5.2 c.

**Balance between the parts is close to additive, and it is shaped.**
- Power-summed, the thirteen solos give −108.4 dB(A) over the held chords. The tutti gives −110.7 dB(A).
- So in company the players take back 2.3 dB. The log names the mechanisms: "the busy texture lightens … −1.3 dB",
  "the string section accompanying in the tutti: … 3.7 dB under" in the oratorio, and the voicing "the top leading".
- The conductor's assistant welcomed the fact that it is the conductor, not the players, who shapes an orchestral
  phrase. The log says "an orchestra: the conductor shapes the phrases (75 %)" (`src/director.cc:395-397`). Chamber
  music keeps its players' own shaping, as it should.

**The ensemble's spread in time is human-sized.**
- On the eight staccato tutti chords the onset spread across the parts is 24–58 ms (standard deviation per beat). We
  took the onset as the −10 dB point of each note's rise; a steepest-rise detector gives 21–49 ms.
- Rasch's measurements of real trios (30–50 ms, to check) fall in the same range. Nothing is robotically simultaneous.

**The reading is musically literate in detail.** The Beethoven log is a list of real orchestral decisions: 2537 bow
strokes planned, 448 retakes, 111 dissonances leaned on, 16 cadential trills, the over-dotting of 24 short notes, a
final ritardando of −18 % over six quarters, and "107 notes took the leader's join or length". The Konzertmeisterin:
"Most section leaders do not mark parts this carefully."

### What the guests object to

#### The conductor's assistant

1. **The orchestra's strings are one player each.**
   - In our 13-part file named "Violin I … Contrabass", the log says `violin 9: one violin: one line (… an
     orchestra's)`, and the same for every string part.
   - The cause is `src/director.cc:3141`. `else if (!c.chords) pick(BowedChoice::kOne, 1, "one line")` comes before
     any orchestral test. Only a plural name ("Violins", `:3027`) or chords make a section.
   - Measured result, A-weighted over the held chords: flute −23.3, oboe −25.6, Violin I −29.9, viola −35.9,
     contrabass −36.8 dB(A). One flute is 6.6 dB over the entire first violins, and the basses are 13.5 dB under the
     flute.
   - In a real orchestra at mf the 14–16 firsts and the 6–8 basses carry the texture. Almost every orchestral MusicXML
     export names its parts "Violin I", "Violin II", "Viola", "Violoncello", "Contrabass" with program 40–43. This
     single line decides the sound of every symphony read from a score.
2. **The unison is unbalanced in a quartet too.**
   - Beethoven op. 18/1 opens with all four in octaves, all marked p: F4 in both violins, F3 in viola and cello.
   - Over the first 1.6 s, relative to Violin I: Violin II −6.4, viola −13.5, cello −8.2 dB(A).
   - The "melody on channel 1" rule (the highest mean pitch) lifts Violin I even where Violin II plays the identical
     notes. No quartet plays a unison with the second violin at a quarter of the first's power.
3. **There is no tempo breathing between the phrases.** The tempo map changes only at fermatas, before the climax and
   in the final ritardando (`src/director.cc:2312-2313`; Director.md "Not built: … agogic catch-up, phrase shaping").
   `-rubato` exists, but it is opt-in and meant for a soloist (`:73-77`). Phrase-final lengthening of 5–15 % (Todd,
   Repp, to check) is the most basic tempo gesture of an orchestra, and a conductor gives it at every cadence.
4. **The dynamic steps are small.** The file's mf (80) to f (96) came out as only +2.6 dB(A) in tutti (−110.7 to
   −108.1 dB(A)). The orchestra's mf→f is nearer 6 dB (to check). This is also an issue of relative dynamics (below).

#### The Tonmeister and room acoustician

1. **Nobody has a seat.**
   - Every part is its own `Ensemble` with its own `Room`, centred at x = 0 (`src/ensemble.cc:229-236`). The design
     document admits this (`OrchestraConfiguration.md:8-12`) but is not built: there is no `PJ_STAGE`, no `-layout`,
     and MIDI pan (CC 10) is not used for placement.
   - Measured by GCC-PHAT between the channels, every part's peak lag is 0.000 ± 0.021 ms, with 1–4 kHz level
     differences within ±1.4 dB. This holds for all four quartet parts, the orchestral flute, horn, timpani, both
     violin parts, cello and contrabass.
   - The quartet's channel correlation is 0.05, the tutti's 0.27: a diffuse field with everything in the middle.
   - The microphone pair is spaced 2 m (`src/room.cc:195`). With Violin I at −5 m and the basses at +6 m, the same
     pair would give about 0.5 ms of time difference and several dB of level difference. The tools exist; the chairs
     do not.
2. **Early lateral sound is missing.**
   - The `concert` shoebox (2.604 : 2.134 : 1) is 31.6 m wide. `-roomimp concert` puts the first side-wall reflections
     at 87–98 ms.
   - The 20–80 ms window, which carries the spaciousness and clarity of a real hall, gets nothing lateral.
   - A Musikverein-type shoebox is about 19 m wide (to check). The Philharmonie's vineyard terraces give lateral
     reflections within 20–40 ms (to check). The room is roughly half as wide as wanted for its volume.
3. **The listening position is a microphone's, not a seat's.**
   - Room to direct sound is −0.2 dB at 8 m. A seat in row 15–25 of the Philharmonie is +8 to +12 dB, beyond the
     critical distance of about 5 m (to check).
   - That is a legitimate recording choice (a main pair over the podium). But it should be named so, and there should
     be an audience-seat option for listeners who want "the hall".
4. **The Christmas Oratorio plays in the church.**
   - The file names its timpani "Timpani", but they sit on the drum channel, so the timpani rule does not fire, and
     the organ sends the piece to `church` (15 000 m³, 4.0 s).
   - Bach's own Thomaskirche is reported at about 1.6–2 s occupied (to check). 4 s turns 3/8 semiquaver runs at
     65/min to mush.

#### The orchestra librarian

1. **No tempo, and the default is 100.**
   - `src/musicxml.cc:1036`: a score without `<metronome>` or `<sound tempo>` plays at 100 quarters a minute.
   - Of the 12 quartet movements in `~/midi/strings`, 10 have no tempo. The tempo words seen (Allegro Vivace Assai,
     Grave) appear only where a metronome mark also exists.
   - Beethoven op. 18/1 i: 427 bars of 3/4 in 771 s, 1.81 s a bar. Players take this Allegro con brio at about 1.3 s a
     bar, and Beethoven's own mark is faster still (to check).
   - Mozart K. 458 iii (Adagio): 53 bars in 127 s, 2.4 s a bar. A real performance takes about 7 minutes, near 8 s a
     bar (to check). It is played more than three times too fast.
   - A librarian's first job is to stamp a tempo on a part. The director, which already knows the era and the note
     values, could do the same.
2. **Word matching by substring.**
   - `src/musicxml.cc:867` takes any `<words>` containing "rit" as a ritardando to 0.8. "con spirito", "spiritoso" and
     "ritmico" therefore slow down for up to two bars.
   - "string" (stringendo, `:868`) also matches "strings".
   - "calando", "mezza voce", "dolce", "stacc. assai", "pizz.", "arco", "con sord." and "senza sord." are ignored. The
     only pizzicato is a GM program change.
   - `<technical>` is not read at all: up-bow and down-bow marks, harmonics and `<pizzicato/>` are lost. A bowing the
     editor printed is overruled by the planner.
   - `:958` turns a `caesura` or `breath-mark` into portato. A caesura is a break in time, not a softer stroke.
3. **The track names are ignored.** The Christmas Oratorio log:
   - Channel 10 "Timpani" (keys 45–50: Bach's A2 and D3 timpani) is played as `tom-10` and `tom-14` of a big band's
     kit: "(the kit tuned: the big band's kit … the toms B1 E2 A2 B2 D3 G3)".
   - The arranger's solo-section program changes on the vocal tracks become instruments. "Soprano Solo/Coro" turns
     into an alto sax, "Evangelist" into a trombone, "Basso Solo/Coro" into a baritone sax, and the continuo organ
     program 18 into a `rock-organ`.
   - A name like "Timpani", "Soprano" or "Evangelist" is the most reliable fact in a file.
4. **The era is guessed while the catalogue number is in the filename.**
   - The oratorio was read as "director: Classical", with "mutes on in 99 of the 211 phrases" and a `muted-trumpet` on
     channel 1.
   - The same run's flute code had recognised "a Baroque catalogue's number" from "bwv" (`src/midifile.cc:3008-3020`)
     but does not pass it to the style. MusicXML gets its era from the composer (`:343`). A MIDI file named BWV, HWV, RV
     or TWV should get the same.
5. **Log noise.** "(the brushes: the final note at … no brush swirls …)" appears in every quartet and orchestra log. The
   first track's name becomes the title ("Flute"). Small things, but they make the log harder to trust.

#### The player born into the German tradition

1. **The pitch is 440 everywhere.**
   - Measured in solo: the oboe's E5 +0.1 c and the flute's G5 −0.0 c against equal temperament at 440. The source
     fixes it ("A4 stays 440 Hz: the orchestra's", `src/pianoinst.cc:133`; strings "tuned in pure fifths down from
     A4 = 440", `src/bass.cc:67`).
   - German and Austrian orchestras tune at 443 (Berlin, Vienna; to check), many others at 442. That is 12 c, and a
     German orchestra's brightness is partly that.
   - The opposite case: A = 415 for Baroque is only an idea in `Baroque.md:141`.
   - What is needed is one `-pitch` (or a director's choice by era and tradition), passed into every calibration.
2. **Everyone aims at the beat.**
   - "the bowed strings: 52 notes early by their speaking time" (log) and the double bass's play-ahead aim every onset
     at the grid. The measured means do the opposite of a German tutti: horn −13, viola 0, Violin I +9, Violin II +15,
     flute +26, oboe +30, clarinet +36, bassoon +47, trombone +57 ms.
   - Those are the −10 dB points; the steepest rise ranks them the same way: horn −1, trombone +51, clarinet +63.
   - So the order is set by each model's speaking time, not by a shared intention. Clarinet against horn is about
     50–65 ms by either measure; trombone against trumpet is 35–51 ms.
   - The German sound is a deliberate, collective lateness behind the beat: the orchestra breathes in, then the broad
     string *Ansatz* sets in together, the basses carrying it. It is not scatter by instrument.
   - Director.md's planned "pocket" (`Microtiming.md` §2) exists for jazz drummers and bassists. There is no
     orchestral equivalent: one shared lateness and attack breadth chosen per tradition, with the low strings defining
     the downbeat.
3. **The intonation fights the leading tone.** The adaptive solve lowers B3, the leading tone, by 9.7 c, the just
   major third over G. The string tradition plays leading tones *high* in melodic context. The `kCueIntone` cue exists
   for a bowed melody (`src/director.h:83`), but the chord solve wins in tutti.

#### The panel, briefly

- **The oboist (HIP)** adds that the oratorio's continuo organ is "a festive tutti: the 8', the 4' and a flute 2'; the
  bass on the pedal's Subbass 16'". A Bach continuo positive plays a Gedackt 8' and little more. The harpsichord was
  also "tuned just, on D" for a Part that modulates.
- **The Hungarian double bassist** notes that the contrabass reaches −10 dB of its note peak about 120 ms after the beat
  in staccato tutti. The steepest rise puts it near 0, so the note speaks, but its body is late. A section of three to
  six would hide it; one player cannot.
- **The cellist** notes the same stereo problem as the Tonmeister. In a studio she would never accept a quartet whose
  four players all image at 0.0 ms.

### Ranked improvements (most audible first)

1. **Orchestral string parts become sections.** In `src/director.cc:3141`, when `s.orchestral` holds (bowed parts with
   two or more wind or brass kinds), give a single-line "Violin I/II, Viola, Violoncello, Contrabass" part a section:
   12/10/8/6/4 for Romantic, fewer for Classical and Baroque. *Verify:* re-render `orch.mid`. The log should say "a
   section of violins", and Violin I in the held chords should rise from −29.9 to within ±3 dB(A) of the flute; the
   contrabass from −36.8 to within 6 dB of the cello.
2. **A tempo where the score gives none.** Read the tempo words (Allegro, Adagio, Andante, con brio, Presto …) from
   `<words>` and `<direction>`. Failing that, estimate a tempo from the era and the note values instead of 100. Fix
   the substring matches (`rit` as a word or `rit.`/`ritard`; `stringendo` only). *Verify:* op. 18/1 i at about 1.3 s a
   bar, K. 458 iii at about 7 min, and a `<words>con spirito</words>` test without a slowdown.
3. **Seats on one stage.** Build `OrchestraConfiguration.md` in its simplest form first: a per-part x offset (European
   layout for Classical and Romantic, Baroque continuo-centre layout), passed as `members[i].x` into one shared room.
   *Verify:* GCC-PHAT lag of the Violin I solo below −0.3 ms and of the cello above +0.3 ms, a 1–4 kHz level difference
   over ±3 dB, and the quartet's channel correlation above 0.3 in the direct sound.
4. **Track names and catalogue numbers.**
   - A drum-channel track named Timpani, Pauken or Timbales goes to the timpani.
   - Vocal track names (Soprano, Alto, Tenor, Basso, Evangelist, Coro) override the program as voices or the choir.
   - BWV, HWV, RV, TWV and BuxWV in the filename set the Baroque style (as the flute already does), which also turns
     off the mutes.

   *Verify:* the `bwv0248a.mid` log shows "timpani", no `tom-`, no sax or trombone on the vocal channels, "director:
   Baroque" and "mutes on in 0".
5. **The unison and the doubled line equal.** Where two parts play the same notes (or octaves) together, turn off the
   "melody over the others" lift for that span. *Verify:* in the op. 18/1 opening, Violin II within 1.5 dB(A) of
   Violin I, and viola and cello within 4 dB.
6. **Phrase-final tempo for the ensemble.** A director-owned lengthening of 4–10 % over the last 1–2 beats of each
   phrase, scaled by the cadence's strength, Classical and Romantic only, with no catch-up needed at a breath. *Verify:*
   inter-onset intervals of the last two beats of each phrase of op. 18/1 longer by that amount against the bar's
   median, the mean tempo within 2 %.
7. **The concert pitch.**
   - `-pitch 443` (and a director default by tradition: 443 for German and Austrian orchestral repertoire if the owner
     wishes; 415 for a Baroque reading), into every calibration and adaptive solve.
   - *Verify:* the oboe's E5 at +11.8 c against equal temperament at 440 (443) or −101.9 c (415), and the whole
     ensemble together within ±2 c.
8. **A narrower concert hall, or explicit early lateral reflections.** Bring the `concert` shoebox to about 20–24 m wide
   (keeping 18 000 m³, as no-integer ratios), or add terrace reflections for a vineyard variant. *Verify:*
   `-roomimp concert` first side reflections at 30–60 ms, with T20 still 1.9–2.1 s.
9. **An orchestral time feel.** One shared lateness (German broad: +20–40 ms, perhaps; to be heard) and a common
   *Ansatz* width set by the director. Each instrument's speaking-time compensation should aim its *perceived* onset
   (the −10 dB point) at that target, not at the start of its sound. *Verify:* the per-part means of `spread10.py`
   within ±15 ms of one shared target, with the per-beat standard deviation still 15–30 ms (human, not mechanical).
10. **A dynamic scale relative to the piece.** mf→f at least 4–6 dB in tutti, with the director setting the span from
    the piece's central mark (the owner's own "dynamics are relative" rule, now built for the singer only). *Verify:*
    the tutti velocity-80 vs. velocity-96 chords at 4–6 dB(A) apart.
11. **Score details.** Read `<technical>` (up-bow, down-bow, pizzicato, harmonic) and the words pizz./arco/con
    sord./senza sord./calando/mezza voce. Make a caesura a short general pause, not portato. *Verify:* a MusicXML test
    with each mark, and the log counting them.
12. **A seat option.** `-seat stalls` (critical distance ×2–3 behind the microphones) for a concertgoer's balance.
    *Verify:* room to direct sound of +8 to +12 dB in `-roomimp`.

*Measurements: `review/orchestra/*.py` (`orchan.py` balance and pitch, `spread10.py`/`spread.py` onsets, `rt.py`
reverberation, `lag.py`/`stereo.py` image, `bal.py` A-weighted levels); logs `tutti.log`, `wo.log`, `sym.log`,
`b18.log`.*



# Round 2: the other instruments (2026-12-11)

The same panel, with guests from each tradition (builders, tuners, repairers, topic experts, players born into the
culture), on the same frozen binary. A note added after the round: the bright piano's silence at v124-127 (keys
chapter, its first finding) is real in the frozen binary but gone in the tree's build of the same evening.

## Across the second round: what the panel would fix first

1. **Velocity as a fader again**: recorder, whistle, ocarina, shakuhachi, pan flute (25-27 dB, the same colour);
   the bagpipe 15.9 dB (it has no dynamics); accordion, bandoneon and harmonica darker at ff; the stick snare, toms
   and bongos darker the harder they are hit; synth basses and leads 21-27 dB in level, not in the filter.
2. **Fixed velocity thresholds change the instrument**: the closed hi-hat played on its shoulder from v100, the ride
   from v112 (37.6 % and 16.6 % of the owner's files' notes); Synth Voice changes vowel between v50 and v80.
3. **The director's style reading**: a jazz walking bass, a sitar's Yaman phrase and a jazz file given "Classical"
   cadential trills (midifile.cc:3189 spares only drums and organs); an Irish reel, an old-time fiddle reel and a
   sequencer line read as "Baroque"; a soul organ vamp given classical hairpins; a flamenco figure "terraced".
4. **Choirs**: no choir sings words (any part with lyrics becomes one soloist); the hymn's tenor and bass wordless;
   the choir sings every style alike.
5. **Ranges folded an octave**: the saxophones' palm-key notes (written E6-F#6), the baritone's low D2 jumping to the
   octave.
6. **Traditions missing or half built**: flamenco (rasgueado, golpe), bottleneck slide, the Wurlitzer, the Richter
   harmonica, the siku's paired rows, the nai's tilted semitones, the shakuhachi's breath and finger strikes,
   koto pressed tones, the charleo, mbira buzzers, three bagpipe drones at the chanter's own pitch, a TR-909, raga
   sympathetic strings.
7. **Tuning**: the shamisen's low strings 83-125 c flat; banjo open strings 21-23 c flat; the harpsichord in just
   intonation on the tonic with a wolf D-A, no historical temperament, A = 440 only; the organ's default near equal.
8. **Code against the rules**: hand-composed seeds in reedplayer.cc:119-120 and player.cc:352.


## Pianos, harpsichord, organs and free reeds

*Panel: the Konzertmeisterin (German school), the oboist (Paris/Vienna, period practice), the timpanist-acoustician,
the Hungarian double bassist, the Seoul-born cellist. Guests, who lead: a Hamburg piano technician (voicing,
regulation, tuning); a harpsichord builder working in the Flemish and French traditions (quills, temperaments); a
North German organ builder and flue/reed voicer of the Schnitger school; an accordion and bandoneon maker from
Castelfidardo; a bandoneonist born into Buenos Aires tango; a Finnish accordionist who also plays in Baltic bands; a
Chicago blues harmonica player.*

**How we worked.** None of us could listen, so every number below comes from the frozen binary (`review/pj`),
rendered dry (`-room dry`) at 48 kHz. We used `-seq` for single keys at velocities 20/40/64/90/110/127, held notes of
6-9 s, and `-play` for small MIDI files and for BWV 525/1. The scripts are in `review/round2/keys/` (`an.py`, `vel.py`,
`inh.py`). Levels are dBFS of the mono render. "Brightness" means one of three measures: the energy above 4.5 f0
against the fundamental in the first 120 ms, the energy above 2.5 kHz against the total, or the levels of partials
H2..H10 against H1. Anything recalled from memory and not checked here is marked *(to check)*.

### What is convincing

**The grand's decay has two stages.** The technician asked first for the double decay of a three-string unison, and
it is there: held at v80, C4 falls 15.6 dB/s over its first second and 3.1 dB/s from 3 to 8 s. C3 falls 12.2 then
3.7 dB/s, C5 14.7 then 2.8 dB/s. The bass is slower (A1: 5.0 then 3.3 dB/s), the top fast (C6: 35.5 then 9.1). Fitted
to the partials of v64 notes, the inharmonicity rises as it should: B = 4.4e-5 at A1, 2.9e-4 at C4, 2.2e-3 at C6.
The tuning is stretched: the fitted fundamental is -8.4 c at A1, -2.7 c at C4 and +3.0 c at C6, against equal
temperament (pianoinst.cc:113, the concert stretch table). "A Railsback curve, a little conservative in the treble,"
the technician said *(to check: Railsback's C6 is nearer +8 c)*.

**Velocity colours the grand's bass.** At C3, the energy above 4.5 f0 rises steadily with velocity: -39.2, -30.4,
-11.6, -7.4, -5.1, -3.7 dB from v20 to v127. At A1, the upper partials against the fundamental go from +5.8 dB (v20)
to +21.3 dB (v127). The level ranges from v20 to v127 are 34-41 dB in the middle (C4: -48.0 to -8.9 dB rms over the
first 0.5 s). The cellist called this "a real instrument's range, not a sample set's".

**The keyboard family is told apart.** The clavinet brightens with the key as the instrument does: its centroid is
x3.5 at A1, x3.2 at C3 and x2.1 at C4 from v20 to v127, over 10-25 dB of level. The electric grand's A1 centroid
rises x6 (160 to 964 Hz) over 23 dB, the pickup instrument's narrower range. On the honky-tonk, the A4 unison splits
into peaks from -7.7 to +2.1 c, about 10 c of spread, and its envelope beats by ~8 dB over 6 s. The bar-room sound is
built in the strings, not added by an effect.

**The single harpsichord register ignores velocity.** With `harpsichord-8`, the rms over the first 0.5 s is
-21.6 ±0.1 dB at C4 and -24.6 ±0.1 dB at C5 from v20 to v127. The builder: "Correct. The key's speed only moves the
moment of the pluck." The quill's release snap over the low strings (harpsichord.cc:108-125), the re-pluck of a
ringing string (:199) and each string on its own bridge of a modelled board are things the builder "had not expected
to find in software".

**The organ's flue families differ in spectrum.** Measured at tet12 from 0.6 to 1.4 s:

| stop (C4) | H2 | H3 | H4 | H5 |
|---|---|---|---|---|
| Principal 8' | -8 | -21 | -19 | -32 |
| Gedackt 8' (stopped wood) | -48 | -22 | -58 | -37 |
| Rohrgedackt 8' (chimney) | -32 | -24 | -43 | -29 |

The stopped pipe has odd partials only. The chimney brings back a little of the even series. Bass flues speak with
a noise transient: the 3-10 kHz band in the first 60 ms stands +15 to +22 dB over the steady tone at C2-C3. The
Principal C2 reaches -3 dB of its steady level in 116 ms, C4 in 68 ms. The voicer called these "plausible for
low-pressure, open-toe Baroque voicing". `meantone` is a true quarter-comma: with C at +10.3 c and E at -2.7 c, the
third C-E is pure (386.9 c). The trio-sonata plan registers BWV 525/1 sensibly: right hand Hauptwerk Rohrflöte 8' +
Octave 4', left hand Positiv Rohrgedackt 8' + Gedacktflöte 4', Pedal Subbass 16' + Octavbass 8'.

**The free reeds are physical.** All three are physical models: the accordion, the bandoneon and the reed organ.
Their reeds are Millot-Baumann reeds (freereed.h:1-30), they share one bellows, and the bellows turns. The musette is
tuned as a tuner would tune it. The outer reeds of the three-voice set stand -19.4/+22.7 c from the middle at G3,
-15.1/+15.1 c at A4 and -9.0/+11.1 c at C6. The cents narrow up the keyboard while the beat rises, from 2.4 Hz at G3
to 3.8 Hz at A4 and 6.0 Hz at C6. The Castelfidardo maker: "a moderate musette, between swing and Paris *(to check:
the Paris tremolo is often 6-8 Hz at A4)*." The bandoneon's phrases open from a nearly closed bellows after a rest,
using the air valve (accordion.cc:551-566). The tango player called this "the first time a machine knew about
*abriendo*". The reed organ brightens with the feet: at C4 the energy above 2.5 kHz goes -17.8, -15.2, -14.6,
-10.7 dB from v30 to v127.

### The objections

#### The Hamburg piano technician

1. **The bright piano goes silent at fortissimo (a bug).** Single keys under `-seq` at v127 give -91 to -95 dB rms
   on G#2, A#2, C3, D3, E3 and C4. Their neighbours give -4 to -9 dB. At C4 the failure starts between v121 (-4 dB) and
   v124 (-94 dB). In one six-stroke render (v20..v127 on C3), the whole file came out near -100 dB, the earlier, soft
   notes too: something is non-finite or huge and the whole render is scaled down by it. Under `-play` the same notes
   sound (-10 dB), presumably because the file player's velocity map keeps them from the top. `-live` takes the
   keyboard's raw velocity and is at risk. Files: `keys/bp/k*.wav`, `keys/v_bright-piano_48.wav`.
2. **The middle register stops brightening above mf.** At C4 the energy above 4.5 f0 is -19.5 dB at v64, -15.1 at
   v90, -14.0 at v110 and -14.4 at v127. At C5 it is -25.6, -21.6, -20.7, then -22.0: darker at ff than at f. Over a
   1 s window, C4's upper partials against the fundamental are -7.5 dB at v64 and -9.8 dB at v127. "On a Hamburg D,
   the ff in the middle gets its edge from the hammer's hard core. Here the core is reached, then the tone flattens
   out." GrandPiano.md §12-13 records the work on the middle's core. The plateau is still measurable.
3. **The soft end has a step.** At C4, v20 to v40 is +16.1 dB (-48.0 to -31.9) and v40 to v64 +10.5 dB. At C4, v20
   is also brighter than v40 (-28.4 against -35.9 dB above 4.5 f0), probably a knock or noise floor showing at the
   softest stroke. A0-A1 shows the same step: +21.6 dB from v20 to v40. In regulation terms, the let-off and the
   pp are uneven.
4. **The treble falls away, with steps.** Grand at v64, A-weighted, first 80 ms: F#5 -19, A5 -23, C6 -26, D#6 -33,
   F#6 -30, A6 -36, C7 -38, C8 -42 dB. The grand loses 23 dB over the top 2.5 octaves, with a 7 dB step from C6 to
   D#6. The upright steps 13 dB between F#6 (-35) and A6 (-48). "I would voice those three keys before anything else."
   *(To check: a concert grand's top octave is quieter at equal key speed, but by ~10 dB, not 20.)*
5. **Pitch glide at ff, as the owner suspects.** The fundamental at 10-210 ms against 1.2-2.4 s: grand A1 v127
   +12.0 c (v20 +2.7), C3 +7.8 c, C4 +5.5 c; upright C3 +15.6 c, A1 +14.7 c. The technician: "A wound bass string
   does glide at ff, but you hear a few cents, not a sixth of a semitone *(to check; tension-modulation studies
   report a few cents)*." This supports the open doubt in memory (piano string nonlinearity).
6. **The honky-tonk's dynamics.** Its range is only 21-23 dB, and at C4 its centroid falls with velocity (786 Hz at
   v20 to 539 Hz at v127). Even a worn bar-room hammer gets brighter when struck harder.

#### The harpsichord builder (Flemish and French)

1. **The tuning is just intonation on the tonic, not a temperament.** The tuning comes from harpsichord.cc:52 and
   :77. Alone (tonic C), `harpsichord-8` measures C +0.7, D +4.5, E -13.5, F -1.7, G +2.0, A -15.6, Bb +17.9 and
   B -11.4 c. D-A is therefore 680 c, a syntonic comma narrow, a wolf on the supertonic. In a major key the dominant's
   own dominant (F-A-C in Bb, when the piece is in Eb) carries the same wolf. "No harpsichordist ever tuned like that.
   A fixed keyboard means a temperament: quarter-comma for a Ruckers, *ordinaire* for a Taskin, Werckmeister or
   Vallotti for Bach." The organ already has meantone, Kirnberger III, Neidhardt and Lehman
   (organ.h:59, `temperamentCentsOf`), and the piano uses them (pianoinst.cc:139-141). The harpsichord reads only
   `PJ_HPSI_TUNING=equal`.
2. **The pitch is A = 440 only.** `PJ_HPSI_A4` (harpsichord.cc:45) is an environment knob with no option. Period
   ensembles play at 415, French music at 392 *(to check)*. The oboist seconded this: "my oboe d'amore cannot meet
   this harpsichord."
3. **The two 8' rows are in perfect unison, so they comb-filter each other.** At harpsichord.cc:81 both 8' choirs take
   the same pitch. They are plucked 1.2-4 ms apart, and the gap depends on key speed (:247), so the 8'+8' level
   depends on velocity: at C5, -24.0, -30.8, -25.0, -24.0, -26.2 and -27.7 dB for v20..v127, a 6.8 dB swing.
   At C4, 8'+8' (-22.3 to -25.5 dB) is quieter than one 8' (-21.6). Two incoherent choirs should add about +3 dB.
   "Two 8's are tuned to each other by ear and never sit exactly together. They live slightly." Twelve repeated
   plucks are also bit-identical (C5 v80: -23.7 dB and a 656 Hz centroid every time). Real quills vary a little from
   stroke to stroke.
4. **The sustain pedal is a register pedal (:241, `hold_ && c >= 2`).** A General MIDI file that sends CC 64 on a
   harpsichord channel suddenly adds the 16' and the 4'. The builder accepts this for a 1950s revival instrument, "but
   then call it that. A historical double has no pedal; CC 64 should hold the keys or do nothing."
5. **Which 8' is nasal is backwards.** The front 8' plucks 15 mm further from the nut and is rounder (:96), but the
   two-manual plan uses it as the upper manual's "brighter and thinner" voice (:229-238). "On a French double the
   upper-manual 8' is the row nearer the nut, the nasal one *(to check the row order on Taskin's 1769)*." The buff
   (lute) stop and the manual coupler are not built (harpsichord.h:28).

#### The North German organ builder and voicer

1. **The default tuning is nearly equal temperament.** `jyrki-spectral` is the default (organ.cc:901). On a held
   C-E-G it settles C-E at 397.0, 396.7, 396.3 and 396.3 c over 0.3-6 s, only 3-4 c under equal and 10 c above pure.
   `jyrki-heuristic` gives 387.6 c. "A Schnitger organ was meantone, often modified, and Werckmeister III became the
   North German alternative from 1691. Werckmeister is missing from your list (Organ.md:113-121). A default that is
   neither a historical temperament nor really pure satisfies nobody." The timpanist countered: the spectral solver
   may judge the Principal's weak H5 (-32 dB) unimportant and so leave the third alone. That is by design. If so, the
   default should say it is "equal temperament, gently adjusted".
2. **Every pitch is 440.** Organ.md:108 keeps A at 440 on both organs (organ.cc:1519). Schnitger's Chorton stood well
   above it *(to check: Hamburg St. Jacobi ~ a' = 489 Hz today)*, and the Janakkala organ of 1993 presumably at 440 or
   a modern Baroque pitch *(to check)*. A `-organ janakkala` that keeps its own pitch would be honest.
3. **Two unison 8' stops beat by about 10 dB.** `-inst organ` draws Principal 8' + Gedackt 8'. Held C4 and C5 swing
   9.6 and 9.3 dB over 1-7 s (0.19 Hz at C4, ~0.36 Hz at C5). Alone, the Gedackt stands +1.2 c (C4) and +1.6 c (C5)
   from the Principal, "the swell box a little warmer" (organ.h:21-23). "A tuner sets the swell's stops to the
   Hauptwerk at the playing temperature. Some drift, yes, but a 10 dB swell every five seconds on one note is a
   cipher of tuning." The cellist pointed out that in a room the two stops' different positions smear this. In a
   dry or close-miked render they do not.
4. **The trio registration changes mid-movement.** The BWV 525/1 log says "a trio ... one registration", then
   "bar 37: the right hand Hauptwerk principal8,rohrflote8, the left Schwellwerk gedackt8,flute4,nasard223". The
   plan changes manual and colour at each section it detects (organplan.cc:566-600). "Bach's trios are played with one
   registration per movement, by one player and no registrant. A Principal in a trio's solo line is also too heavy;
   trio colours are flutes and mutations of equal weight."
5. **The treble speaks without a transient.** The 3-10 kHz attack transient is +15 to +22 dB at C2-C4 and -11 dB
   (below the steady tone) at C5-C6, on all three flue stops. No stop has the Principal's octave speaking first:
   H1, H2 and H3 reach -6 dB at 130/150/100 ms at C2 and 60/60/50 ms at C4. "A Schnitger treble principal has a
   short, clear consonant. Here the treble starts like a sine." The director's log also reports, for the organ,
   "vibrato: an ornament, long notes only" and the brushes' last note: lines meant for other instruments
   (bwv525.log).

#### The Castelfidardo maker, the Finnish accordionist and the tango bandoneonist

1. **The free reeds darken as they get louder.** The energy above 2.5 kHz against the total:

   | | v30 | v64 | v100 | v127 |
   |---|---|---|---|---|
   | accordion C4 | -9.2 | -8.8 | -9.5 | -13.4 dB |
   | accordion A4 | -8.7 | -9.1 | -9.5 | -12.2 dB |
   | bandoneon A4 | -13.4 | -15.3 | -16.8 | -17.2 dB |

   Meanwhile H2 grows to +12 dB over H1 on the accordion at v127. The maker: "Pressure brings the reed's edge and the
   upper partials. A pushed accordion gets louder *and* harder." *(To check against measured free-reed spectra
   against pressure.)* The accordion's range is only 12 dB at C4 (-38.8 to -26.6 dB), 11 dB at G3. This is the
   orchestra chapter's "dynamics as a fader" again.
2. **The bandoneon's marcato swells instead of striking.** C6 at v100 and v127 takes 415 and 575 ms to reach -3 dB
   of its level, and A4 at v127 takes 275 ms. The bellows' pressure climbs after the key, 5-6 dB in ~0.6 s. Softer
   notes speak in 40-65 ms. The tango player: "The *marcato* in four is the bellows already loaded and the button
   slammed. Here ff is the slowest attack on the instrument." The director has no tango, milonga, polka or humppa
   reading at all: nothing matches in director.cc or musicxml.cc. *Arrastre* (the drag into the downbeat), *síncopa*
   and the *marcato en cuatro* are not planned.
3. **The musette swings at ff.** At C4 v127 the envelope's tremolo is 17.1 dB deep, against 5.5-5.7 dB at v64-v100.
   Beat frequencies estimated from the envelope also move between 5.5 and 8.3 Hz with velocity at C4. The Finnish
   player: "The tremolo is the tuner's, not the bellows'. It should not change character with the dynamic."
   *(Possibly a bellows turn inside the measured window; `PJ_ACC_TRACE=1` would show it.)*
4. **The left hand.** The accordion's keys below C3 are simply "the bass, 16' + 8'" (accordion.h:17). There is no
   Stradella system: no bass/counterbass rows, no chord buttons with their narrow-octave voicing. The Finnish
   accordionist: "Humppa and the Finnish tango live on the oom-pah of fundamental bass against a three-reed chord
   button. A piano-like left hand in the bass reeds is not the sound."

#### The Chicago blues harmonica player

1. **There is no blues harp.** GM 23 is a 16-hole chromatic in C (harmonica.h:1). Chicago blues is the 10-hole Richter
   diatonic played in second position. Its voice is the draw bends, where blow and draw reeds share one chamber with
   no valves: 2 draw a whole tone, 3 draw a minor third. Overblows, the tongue-slap/tongue-split and the amplified
   tone (a bullet microphone cupped into a small tube amp, overdriven) are its other parts. None is built. "The
   chromatic is Stevie Wonder or Toots. Little Walter is a ten-hole Marine Band through a Bassman *(to check the
   models)*."
2. **The bends are unlimited.** A pitch-bend ramp to -2 semitones reaches -200 c on every note we tried: D4 draw, G4
   draw and the blow C5. The tract-tuning model is good (harmonica.cc:481-486, :631-645), but a valved chromatic bends
   draw notes maybe a semitone in the low register and hardly bends blow notes *(to check)*. The bent note should
   also thin and darken. It should not be a free 200 c.
3. **pp speaks late, ff dulls.** A4 at v30 is silent for ~150 ms, then reaches -3 dB at 680 ms; v64 needs 420 ms.
   At v127, A4's H4..H6 fall to -20/-23/-46 dB from -14/-8/-20 at v100, and C6 at v127 is 3.3 dB *quieter* than
   at v100 (-22.7 against -19.4 dB), with H2 falling from -0 to -15 dB. "Hit a harp hard and it barks or it chokes.
   It does not go round."

### Board comments

The **Konzertmeisterin** took the harpsichord's tuning first: "For continuo with strings, just intonation on the
tonic is worse than equal temperament once the bass moves to the dominant's dominant. We tune our thirds to the
keyboard, so the keyboard must have one tuning." The **oboist** added A = 415 and was the hardest on the organ's
trio registration: "A trio is a conversation of three equal colours. A Principal shouts." The **timpanist** defended
the measurements of the grand's decay and inharmonicity as "the best physics in this chapter". He asked that the
bright-piano silence be fixed before anything else: "a fault that silences a note at ff in live playing is not a
question of taste." The **double bassist** liked the honky-tonk's unison and the accordion's moderate musette ("our
village accordions beat slower than Paris"), and disagreed with the Finnish player on the tremolo at ff: "in a
village band the bellows *do* make it wilder." The **cellist** warned that dry mono renders exaggerate the organ's
beating and the harpsichord's comb filter, "but a close-miked recording is a dry render, and both should survive
it".

### What to improve, most audible first

1. **Fix the bright piano's ff silence.** At v124-127, G#2-E3 and C4 give -91 to -95 dB under `-seq`/`-live`, and
   one such note scales the whole render down. *Verify:* `-inst bright-piano -seq "on K 127 wait 0.6 off K"` for
   every K from 21 to 108 within 3 dB of K±1. A six-velocity render keeps its v20 note at about -46 dB.
2. **Temper the harpsichord.** Route `temperamentCentsOf` (organ.h:59) into harpsichordDesign (harpsichord.cc:77) and
   add a period pitch (`-tuning harpsichord;meantone`, an A4 option, 415). Make a historical temperament the default
   for Baroque pieces, and keep tonic-just as an option. *Verify:* `harpsichord-8` C4..B4 against the temperament's
   table within 1 c. D-A must be over 690 c in every default.
3. **Detune the harpsichord's two 8' a little.** Tune them ~0.3-1 c apart, or randomise their phases, so 8'+8' is
   louder than one 8' and steady across velocity. *Verify:* `harpsichord` C4/C5 v20..v127 rms within ±1 dB, and
   ≥ +2 dB over `harpsichord-8`.
4. **Make the free reeds brighter, not darker, with pressure, and widen their range.** This covers the accordion,
   the bandoneon and the harmonica. *Verify:* the energy above 2.5 kHz rises monotonically from v30 to v127 at C4/A4,
   the accordion's range is ≥ 18 dB *(target to check)*, and harmonica C6 v127 is ≥ v100.
5. **Give the bandoneon's ff an immediate marcato.** Pre-load the bellows on a strong accent and add a tango reading
   to the director (marcato en cuatro, arrastre, síncopa). *Verify:* bandoneon C6/A4 at v127 reaches -3 dB in under
   60 ms. A tango file's log names the style and its marcato beats.
6. **Even the grand's and the upright's treble.** Revoice D#6-C8 (grand) and A6 up (upright) so that neighbouring
   keys at v64 step under 3 dB and the top 2.5 octaves fall ≤ 12 dB A-weighted. *Verify:* the `top/row_*.wav` scan
   (A-weighted, first 80 ms).
7. **Let the middle keep brightening to ff.** Fix the C4 and C5 brightness plateau and smooth the v20 to v40 step.
   *Verify:* at C4 and C5 the energy above 4.5 f0 rises monotonically from v20 to v127, by ≥ 3 dB from v90 to v127.
   The level step from v20 to v40 is ≤ 12 dB.
8. **Reduce the pitch glide at ff.** Bring it to the published few cents. *Verify:* early/late f0 at v127 is ≤ 5 c at
   A1, C3 and C4 on grand and upright (the `inh.py` method).
9. **Organ: one registration per trio movement, Werckmeister III, and a pitch per organ.** Also reconsider the
   default tuning, or name it honestly. *Verify:* the BWV 525/1 log shows one registration. `-tuning werckmeister3`
   gives C-E 390 c and C-G 700 c. `-organ janakkala` prints its pitch.
10. **Tune the swell's stops to the Hauptwerk at playing temperature.** Alternatively, couple unison pipes on one
   chest so they draw together. *Verify:* `-inst organ` held C4/C5, envelope swing ≤ 3 dB dry.
11. **A 10-hole diatonic blues harp (GM 23 in blues files) with bends limited by its holes, overblows and an
    amplified bullet-mic voice.** *Verify:* 2 draw bends a whole tone and 4 draw a semitone at most. A blues file's
    harmonica is the diatonic, in second position.
12. **A Stradella left hand for the accordion, and the harpsichord's buff stop and coupler.** The pedal should not
    change the harpsichord's registers. *Verify:* a polka/humppa file's left hand sounds root+counterbass and
    three-reed chords within one octave. On a harpsichord channel, CC 64 no longer adds the 16'/4'.
13. **Smaller items.** Give the organ treble a short speech transient (C5-C6 attack 3-10 kHz ≥ steady +3 dB). Give
    the harmonica's pp a quicker speech (A4 v30 at -3 dB in < 150 ms). Keep the director's string, brush and vibrato
    lines out of organ-only logs.


## Guitars and basses

*Panel: the Konzertmeisterin (German school), the oboist (Paris/Vienna, period practice), the timpanist-acoustician,
the Hungarian double bassist, the Seoul-born cellist. Guests, who lead: a classical guitar maker of the Granada and
Madrid school (fan bracing), a steel-string and archtop luthier, an electric guitar and bass tech (pickups, setup,
amplifiers), a flamenco guitarist born in Andalusia, a choro and bossa nova guitarist from Rio, a jazz bassist from New
York, and a player raised on Delta blues. The panel and its guests are invented.*

**How we worked.** We could not listen, so we measured. Everything was rendered with the frozen binary (`review/pj`),
dry, at 48 kHz, with `PJ_PLAY_VELMEDIAN=127`. We wrote small MIDI files: a velocity ladder (v20/40/64/90/110/127; E3 on
the guitars, A1 on the basses, director off); three long notes per instrument for the decays; a scale in minor thirds
for the tuning; the open strings. For the idioms we wrote a folk strum (D DU UDU), a bossa nova (thumb and a three-note
chord), a rasgueado-like sextuplet figure with a Phrygian picado run, a Delta-style lick with wheel bends of a quarter,
a half and a whole tone, a slap groove (thumb, octave pop, ghosts) over a kick and snare, a walking F blues over a swung
ride, Freddie Green four-to-the-bar on the jazz guitar, power chords and triads on the distortion guitar, and natural
harmonics. We also rendered two real files from `/home/jyrki/midi` (`benblues.mid`, `georgia.mid`) for their logs. The
files are in `review/round2/guitars/` (`mid/`, `wav/`, `log/`, `tools/`). Levels are dBFS. Anything recalled from memory
and not checked here is marked *(to check)*.

### What convinced us

**The plucked string is real mechanics.** The maker read `src/guitar.h:1-50` aloud: two polarisations per string, every
string ending on one bridge that stands on the body, a flesh-then-nail release, fretted strings as shorter strings. The
classical body in `src/guitar.cc` (`classicalGuitar`) places the air mode at 100 Hz, the top at 200 Hz, then 236, 290 and
400 Hz and about twenty plate modes up to 3 kHz. "That is a Torres-plan, fan-braced guitar," she said: air near 95-105,
top near 190-210 *(to check)*. The decays obey the physics. On the nylon guitar, E2 falls 20 dB in 2.9 s, E4 in 0.9 s,
E5 in 0.2 s. On the steel dreadnought the same notes take 4.6, 2.7 and 1.7 s. The electric basses sustain, as solid
bodies do: E1 takes 2.7 s, A2 3.6 s, A3 4.8 s.

**The tuning is clean.** Across E2..G5 (in minor thirds) the jazz guitar stays within ±2 cents and the clean guitar
within ±8. The electric, fretless and slap basses stay within ±5 c for most notes, at 0.57 s into each note.

**Bends land.** The blues lick asked the wheel for +50, +100 and +200 c. The steel guitar measured +51, +101 and +200;
the overdriven guitar +52, +102 and +200 (`tools/` bend tracking, 50 ms windows). The log names the bent notes and
leaves none on an open string. "Good," said the Delta player. "A guitar that knows you can't bend an open string."

**The strumming hand.** The folk pattern was read as a pattern: "24 strums: 12 down, 12 up, folk strum 100 %". The
strum's centre was put on the beat, with keys early by up to 19 ms (`log/strum_steel.log`). The nylon strum crosses six
strings in 37 ms, 6.5-10 ms a string (`PJ_GUITAR_STRUMDEBUG`). An up stroke takes four strings, treble first. The
Seoul-born cellist liked that the anchor is the stroke's centre and not its first string. "That is how a studio hears a
strum against a click."

**The jazz guitar knows its jobs.** Freddie Green time was recognised: "16 four to the bar -6 .. -2 ms", all down
strokes, with the inner voice singing (`log/comp_jazz.log`). `src/jazzguitar.h:1-55` describes a laminated archtop with
flatwounds into a Polytone-like amplifier and a closed 15-inch speaker. Pick place, pick thickness, bevel and Wes's
thumb are all modelled. The NY bassist: "Whoever wrote that has stood next to a jazz guitarist."

**The slap bass has a grammar.** With `PJ_SLAP_COUNT=1` the groove gave "thumbs 12 pops 16 ghosts 16"
(`src/ebass.cc:641-657`): pops on octave leaps, ghosts as soft short notes. The ghosts sit 31-35 dB under the thumbs.
That is a plausible "tick" under the groove.

**The electric chain is built from circuits.** The tech read `Amplification.md` §3-§4: a pickup as a coil's EMF with a
comb at its place, an input loaded by a cable, valve stages. The high-gain head distorts at its fourth stage. The bass
stack: 5 % distortion on the hardest pick attack, under 1 % at mezzo-forte. On the distortion guitar the level stays
almost flat from v20 to v127 (4.3 dB) while the centroid rises from 2.3 to 3.2 kHz. "That's a high-gain amp," he said.
"The pick changes the colour, not the volume."

### Objections

#### The Spanish maker: the nylon guitar is too dark, and its G string is flat

- **Spectrum.** At v90, E3's third-octave bands above 1 kHz lie 33-44 dB under the strongest. From 2.5 to 4 kHz they lie
  60-76 dB under (`wav/vel_nylon.wav`). The 5th to 12th harmonics are 24-70 dB under the fundamental. The centroid of
  the first 100 ms is 217 Hz at v20 and 382 Hz at v127. The steel guitar's is 1434-1877 Hz, five times higher. "A cedar
  or spruce top played with nails has its *brillo* at 2-4 kHz," the maker said. "Here the nail is described in the code
  and then disappears." A nail-plucked classical guitar should not be 60 dB down at 3 kHz *(to check against a measured
  rest stroke)*.
- **Treble sustain.** E5 falls 10 dB in 0.14 s and 20 dB in 0.22 s. A good concert guitar's 12th-fret E sings for
  seconds. The two-stage decay's first stage is too strong in the treble.
- **Open G.** The open G string measures **-13 c**, the same at 0.05 s and at 0.5 s, at v64 (`wav/open_nylon.wav`).
  Every other open string is within ±3 c. The G (a plain, thick nylon string) is the one a guitarist retunes all
  evening, but -13 c is a mistake, not a character.
- **No tension pitch glide.** `GuitarSpec::stretch` is zero for every guitar (`src/guitar.h:152-162`). Only the
  electric bass sets it (`src/bassspec.cc:155-164`), and `research/guitars.md:695` lists tension modulation as "not
  built". A hard nylon or steel pluck should start a few cents sharp and settle *(to check: magnitude)*. The code to do
  it is already written.

The timpanist added the acoustician's caution: the nylon guitar's darkness may come from the two virtual microphones
(`side` in the body modes). "Measure the bridge force before blaming the nail."

#### The flamenco guitarist: no rasgueado, no golpe, no compás

- `Strumming.md` §2.3 says it plainly: "The fingers' roll (rasgueado), the tap on the top: none". Our sextuplet figure
  was played as strict pick-like alternation, "26 strums: 13 down, 13 up, sixteenths 100 %". Each down stroke spread
  over six strings in 36-37 ms; each up stroke took four strings in 23-26 ms (`PJ_GUITAR_STRUMDEBUG`, `log/flamenco_nylon.log`).
  "A rasgueado is four or five fingers flicking out one after another," he said. "Each flick is fast, the roll is
  continuous, and the *a-m-i* sequence makes the accent. This is a strummer with a metronome."
- The stroke spacing measured 68, 74, 88, 81, 91 and 73 ms against a written 83 ms. Strokes moved by up to 63 ms
  ("26 strokes' keys early by up to 62.9 ms"), and the director added 10 tempo events. Then the director read the
  piece as "Baroque, terraced dynamics". Nothing in the code recognises a 12-beat compás (soleá, bulerías) or the
  Phrygian cadence.
- There is no flamenco guitar: no cypress body, low action and its buzz, golpeador or tap. The picado run was played
  with "6 slurs" out of 19 notes. "Picado is the opposite of slurring: every note rest-stroked, i-m."

#### The Rio guitarist: the bossa chord is plucked, not strummed

- A three-note chord in our bossa (G3-C4-E4 over a thumb A2/E2) was taken as a strum: "7 strums: 3 down, 4 up". The
  strings came 13-20 ms apart, the treble first on the up strokes (`log/bossa_nylon.log`: "s3 17.0 s4 9.2 s5 3.0").
  The rule in `src/guitarinst.cc:909-911` sends three strings within 60 ms to the strumming hand. "In João Gilberto's
  *batida* the thumb plays the bass and *i-m-a* pluck the chord together, as a block. There are no up strokes. The
  spread is a few milliseconds, and the off-beat chord is often a little ahead and short." He wanted "the hand: bare"
  to mean fingers, not a strum, when the chord has three or four notes and a separate thumb bass.
- Nothing knows the choro: the seven-string guitar's *baixaria* lines, the cavaquinho's chop. `src/sing_latam.cc:114-128`
  recognises bossa and samba for the singer. "Give the guitarist the same ears."

#### The NY jazz bassist: the walking line got trills, and the strings are gut

- **Ornaments on a walking bass.** Our F-blues walk over a swung ride was read as jazz ("off-beats swung 100 %, the
  bass in beats 100 %"). The same director then gave it "Classical, hairpins to each phrase's climax" and "4 cadential
  trills": "the ornaments written in: 4, 12 notes" (`log/walk_dbass.log`). The guard at `src/midifile.cc:3189` excludes
  only drums and organs. "Nobody trills a walking line. Ever."
- **Gut, always.** `src/bassinst.cc:380-383` always restrings the plucked double bass with `jazzGutStrings()`. E1 falls
  10 dB in 0.11 s and 20 dB in 0.63 s; A3 falls 20 dB in 0.27 s. The third-octave band at 1 kHz is 59 dB down, at
  2.5 kHz 107 dB down. "That is Jimmy Blanton's or Paul Chambers' bass. Since about 1970 the New York sound is steel
  strings, a pickup and an amplifier: a long 'mwah' and some growl at 1-2 kHz" *(to check: era dates)*.
  `Amplification.md` §7.8 already lists the piezo pickup as missing. Choose the strings and the pickup by era, as the
  piano and the drum kit are chosen.
- **The pluck does not brighten.** The bass's 100 ms centroid is 196, 175, 188, 183, 199 and 194 Hz from v20 to v127,
  flat. The level does rise 21 dB. The electric bass's centroid goes from 227 to 773 Hz. "When I dig in, the note gets
  a front," he said. The Hungarian bassist agreed: "It's the same in a village band with gut. Pull harder and it
  snaps."
- In `georgia.mid` the director read "a piano and an upright bass" (channel 12 is the double bass), but the kick was
  chosen as "jazz-kick-20: an electric bass or an organ trio ... an electric bass" (`log/real_georgia.log`). The bass's
  identity is read two ways in one log. There the bassist also slapped 7 of 292 notes (bars 31-94) in a ballad. "A slap
  in *Georgia*? Once, maybe, at the bridge."
- We could not measure the "plays ahead" rule (26 ms at E1). Our onset detector failed on legato walking
  (sd 38-58 ms, `tools/walk.py`). The log reports "the bass -2.1 .. -0.1 ms" for the pocket and "the front edge (ahead,
  every quarter whole)".

#### The electric tech: the slap pops are buried and the slap peaks overload the mix

- In the groove the octave pops measured **8-18 dB under the thumbs** in peak level: thumbs -1/-2 dBFS, pops -10/-20
  (`wav/slap_only.wav`, same velocities). With `PJ_SLAP_FORCE` on the same A1 key at v110 the thumb measured
  0 dBFS peak and -16 dB RMS over 50 ms; the pop -8 and -21. At v127 the pop was **softer than at v90** (-28 vs -20 dB
  RMS). The thumb, too, went down from v64 to v90 (-18 → -23). "A pop is the loudest thing on the stage," he said. "On a
  Jazz Bass you back the bridge tone off because of it."
- Crest factor: the slap bass alone peaked at 3.64. The output limiter pulled the whole song down **7.9 dB**
  ("peak 3.64: the whole song -7.9 dB down"). The fingered bass on the same groove: 1.35 and -1.7 dB. Its crest factor
  was 29 dB against 20 dB fingered. Slap players' rigs nearly always compress *(to check)*. As it stands, one slap
  bassist turns down the whole band.
- Even single notes overload: one dry electric-bass note at v110 peaks at 1.30 ("the limiter on for 326 ms"). So do the
  fretless and the muted guitar (1.12). The gain staging leaves no headroom for one instrument alone.
- The direct share is one rule for all basses: 80 % DI in jazz, else 20 % (`src/ebass.cc:22-25`). Funk slap is a
  DI-dominant sound, and the presets' own 75-80 % never play (`Amplification.md` §6).
- **Guitar speakers are filters, not loads** (`Amplification.md` §6-7). On the jazz guitar the bands at 2.5, 3.2 and
  4 kHz lie 82, 125 and 130 dB under the peak, a brick wall. "Flatwounds and a 15-inch speaker are dark," he said, "but
  the pick still clicks at 3-4 kHz. A real cone breaks up; it doesn't stop."

#### The Delta-blues player: the blue note has to be found

- The bend held at +200 c, then a vibrato that went **above** the target: +200 to +213 c (`wav/blues_steel.wav`). "On a
  bent note you vibrate by letting it down and pushing it back. The pitch dips below the target; it doesn't go past
  it" *(to check: player practice varies)*.
- `src/bassplan.cc:360-384` (`readsBlues`) calls a piece blues only with 12+ bars, 85 % of the bars on I, IV and V, and
  a flat seventh heard in the band in 45 % of them. `benblues.mid`'s double bass was "not blues: 100 % of the bars on
  I, IV and V, the flat seventh in 15 %". A one-chord Delta boogie or a solo guitar never passes. There is no bottleneck
  slide: a glass or metal bar's continuous pitch, the strings' rattle, the damping behind the slide. "Half of Delta
  blues is played with a slide or in open G or D," he said. The director's tunings include open E (the flamenco log
  says "spectral: open E") but nothing in the player knows the slide.
- In `src/guitarinst.cc:1221-1222` the root and fifth of a major chord are pushed up round the guitar's sharp third.
  "In the blues the third sits between minor and major. Pushing the chord towards a sweet major third is the wrong
  direction in E."

#### The steel-string and archtop luthier

- The steel guitar's open D measured -7/-5 c and its G2 (3rd fret) wandered from -19 to -74 c in the first 0.5 s. Its
  E3 held at -10 c. Most other notes were within ±5. "A dreadnought's low strings settling ten cents flat for half a
  second is not physics. It's a wrong rest tension."
- Natural harmonics: the 12th-fret ones are pure (the lower octave 55-78 dB down). E4 at the 5th fret (n=4 on E2) still
  has its lower octave only 12 dB down, and B4 and E5 have the lower partials 20-29 dB down. "A finger laid on a node
  damps the modes that move there. Here it lets them through."

### The board

The **Konzertmeisterin** looked at the velocity ladder. The dynamic range is wide enough, 16.8 dB (nylon) to 25 dB
(clean guitar), better than the orchestral woodwinds. The colour does not always follow it. Nylon's centroid goes from
217 to 382 Hz and the double bass's does not move. "The same complaint we made about the flute."

The **oboist** asked for idiom by tradition, not by family. Strums, bossa blocks, rasgueado and picado are different
techniques, and the code has one strumming hand with knobs. She liked that the Baroque reading did not hurt the strum,
but noted that the flamenco figure got "Baroque, terraced dynamics".

The **timpanist** wanted every brightness claim made on the body's input force. The 1/3-octave spectra are taken after
the body, the pickups, the amplifiers and the microphones, so the darkness of the nylon guitar and the double bass may
come from the radiation or microphone model, not the pluck.

The **Hungarian bassist** sided with the New Yorker on the pluck: no change of colour with force is the largest flaw in
the bass. He also asked that the hammered and pulled notes in the walking line ("3 hammered or pulled") be checked in a
listening file. A village bassist hammers, a bebop bassist hardly does.

The **cellist** flagged the gain staging. A solo bass note should never reach the master limiter at v110 dry, and the
slap bass pulling the mix 7.9 dB down would ruin any pop mix. She also flagged the jazz guitar's 8 ms gesture window
(`src/jazzguitar.h:50`: "every note 8 ms late: a constant"). It should be compensated if it is not.

### Ranked improvements, most audible first

1. **Make the slap pop loud, and the slap rig's peaks sane.** Pop ≥ thumb in peak level at the same velocity, both
   monotonic with velocity; add the slapper's compressor and the presets' DI share. *Verify:* `PJ_SLAP_FORCE=1/2` on the
   v20..v127 ladder (`mid/vel_slap1.mid`): pop peak within ±3 dB of the thumb and rising; `mid/slap_slap1.mid` with
   `-only slap-bass-1`: the limiter's "whole song down" under 2 dB.
2. **No ornaments on a walking or a rhythm bass, and none on jazz parts at all unless jazz ornaments.** Gate
   `src/midifile.cc:3189` by the bass role and the jazz reading. *Verify:* `mid/walk_dbass.mid` logs "the ornaments
   written in: 0".
3. **Bossa and fingerstyle chords as a block pinch.** With a separate thumb bass and 3-4 chord notes, pluck with
   *i-m-a* together (spread under ~5 ms *(to check)*), no up strokes; the off-beat chords short. *Verify:*
   `mid/bossa_nylon.mid` with `PJ_GUITAR_STRUMDEBUG=1` shows no "strums" and a spread of a few ms.
4. **The double bass by era: steel strings, pickup and amplifier after ~1970; a pluck that brightens with force.**
   *Verify:* `mid/vel_dbass.mid`: the 100 ms centroid at least ×2 from v20 to v127; `mid/dec_dbass.mid`: E1's -20 dB
   time over 2 s with steel strings; the third-octave band at 1.6 kHz within 50 dB of the peak.
5. **Brighten the nylon guitar's nail and treble sustain.** Check the bridge force first (the timpanist's point), then
   the radiation. *Verify:* `mid/vel_nylon.mid`: v90 centroid over ~800 Hz *(target to check against a recording)*,
   the 2-4 kHz bands within ~35 dB; `mid/dec_nylon.mid`: E5 -20 dB after ≥1 s.
6. **Headroom.** One dry note of any guitar or bass at v127 should peak under 0 dBFS. *Verify:* `mid/vel_*.mid`: no
   "limiter on" lines.
7. **Rasgueado, golpe and the flamenco guitar.** Finger rolls (*e-a-m-i*, each finger a fast flick), the tap on the
   golpeador, picado as rest strokes without slurs; a flamenco body (cypress, low action) and compás recognised before a
   Baroque reading. *Verify:* `mid/flamenco_nylon.mid`: the log names the rolls and taps, the strokes' gaps within ±5 ms
   of the written 83 ms, and no "Baroque".
8. **Tune the rest strings.** Nylon open G (-13 c), the steel's D, G2 and E3, and the clean guitar's low strings
   (-2..-8 c). *Verify:* `mid/open_*.mid`, `mid/tun_*.mid` with `tools/tun.py`: every note within ±4 c at 0.1-0.5 s.
9. **Tension modulation on the guitars** (set `stretch`/`stretchTuned` as `bassRetuned` does). *Verify:* a v127 E2 on
   steel and clean starts a few cents sharp and settles within 0.5 s; v64 stays within ±2 c.
10. **The guitar speaker as a physical load that breaks up** (`Amplification.md` §7.1). *Verify:* `mid/vel_jazz.mid`:
    the 3.2-5 kHz bands at v127 within ~50 dB of the peak, rising with velocity.
11. **Bottleneck slide, a blues reading that a solo Delta guitar can pass, the blue third left alone.** *Verify:* a
    one-chord E boogie gets "blues" in the log; the major-third push (`src/guitarinst.cc:1221`) off in blues; the
    bent-note vibrato dips below the target.
12. **Purer natural harmonics at the 5th and 7th frets.** *Verify:* `mid/harm2_harm.mid`: the lower partials ≥30 dB
    under the harmonic for every n.


## Saxophones, recorders and the world's flutes

*Panel: the Konzertmeisterin (German school), the oboist (Paris/Vienna, period instruments), the timpanist-acoustician,
the Hungarian double bassist, the Seoul-born cellist. Guests, who lead: a saxophone maker and repair technician of the
Paris Selmer tradition (necks, pads, mouthpieces); a recorder maker who builds Baroque copies and voices windways; a
shakuhachi maker and a player born into Japanese honkyoku practice; a Romanian nai player and an Andean siku player;
an Irish tin-whistle player; a jazz tenor player raised in Harlem. All are invented.*

**How we worked.** We used the frozen binary (`review/pj`) and rendered dry at 48 kHz. For the instrument alone we used
`-seq`: held notes at v20/40/64/90/110/127 on one key, and range scans at v80 (0.9 s a note). We built small GM files
in Python and played them with `-play`, using `PJ_PLAY_VELMEDIAN=127` and `-director off` for the velocity sweeps. The
idiomatic tests were a jazz ballad on tenor and alto over walking bass and ride (66 bpm, the sax soloed with `-only 1`),
a swing line, an Irish reel on whistle, a slow honkyoku-like line on shakuhachi, a doina-like line on pan flute, and a
Baroque line (`-style baroque`) on GM 74. The scripts are in `review/round2/winds/tools/` (`an.py`, `sweep.py`,
`velplay.py`, `notes.py`, `longnotes.py`, `mid.py`). Pitch comes from autocorrelation on 40 ms frames. "Noise share" is
the energy outside ±8 % bands round the harmonics, as a share of the total. Figures recalled from memory are marked
*(to check)*.

### What is convincing

**Saxophones: dynamics are the instrument, not a fader.** On alto C#4 (sounding, `-seq`, no gain), level rises 12.7 dB
from v20 to v110 and the centroid rises from 3.5 to 5.6 x f0. H3 goes from +2.7 to +10.4 dB over the fundamental. With
`-play` gain the span is 28 dB. The tenor behaves the same way (11.6 dB dry, centroid 1.9 -> 3.2 x f0), and so do the
soprano (13.1 dB, 2.6 -> 3.2) and the baritone (11.2 dB, 2.4 -> 3.3). The soft side is darker, which comes from the
lower lip's damping, the subtone (`reedplayer.cc:61-65`, `PJ_SAX_COLOUR`). This is the behaviour the orchestra panel
missed on flute, oboe and bassoon. The saxophone maker: "Soft is dark and loud is bright, with no gain knob in between.
That is a saxophone."

**Tuning once a note has settled** is within ±1 c over most of the soprano, alto and tenor compass (range scans, v80).
The worst held note is the tenor's written D6, at +3.7 c. Key clicks exist (`tube.cc:446`), as does a brass bell wall
(`saxwall.cc`).

**The jazz scoop is chosen by rule, as a player chooses it** (`reedplayer.cc:197-213`). It is more likely on accents,
at phrase starts and after leaps up, and it lies 40–80 c under the note. Measured on the tenor ballad: 1 of 14 notes,
the A4 after the Bb4 climax, started at −75 / −45 / −15 c at 10 / 30 / 60 ms. That is a real jazz inflection, and a
sparing one. The Harlem tenor would use it more in a ballad, but he accepts it as idiomatic.

**The recorder player picks the instrument.** `recorders.cc` sends each phrase to the soprano, alto, tenor or bass by
its compass and breaks only where a player can breathe. Duct chiff grows with the tongue. On the alto recorder, the
noise share in the first 30 ms is −7.0 / −3.4 / −2.1 dB at v40 / 90 / 127, against −38 dB in the steady note. The
recorder maker: "That is a windway being voiced, not white noise added."

**The whistle's cut is built and sounds right.** In `-seq`, a repeated F#5 with the air kept on gets a 16 ms grace
+240 c above the note: hole 3 lifted, `player.cc:298-310`, after Larsen.

**Pan flute.** The stopped pipes have the aerodynamic jet offset (research/panflute.md §7c). On a held A4, H2 sits
40 dB under the fundamental and H3 8.5 dB under, as odd-dominant as Fletcher's player. The steady noise share, −22 dB,
is the breathiest of the family, as it should be. Pitch holds within ±2 c from v20 to v127. A director's glide on the
pan flute becomes a run over the pipes (`performer.cc:61-66`). The vibrato comes from the hand and the diaphragm: on
held notes it is ±21–26 c at 4.9–6.6 Hz in the second half. The nai player: "Late and deep on the high note. Yes."

**Shakuhachi.** The bore is tuned so that Ro (D4) and the natural notes sound at the pitch the bore gives
(`designs.cc:715-771`, `NoteInfo::natural`). The vibrato is the head's (yuri, `player.cc:559-566`). Measured on the
honkyoku line it is ±12–25 c at 4.4–5.6 Hz, coming in after the first quarter of each long note, which is the right
shape. The instrument is aimed up and down, not swayed (`midifile.cc:8525`).

### The guests' objections

**1. The saxophone maker: "Your altos stop at written Eb6, and you throw away F6."** The compass is written Bb3..D6 on
the soprano and Bb3..Eb6 on the alto, tenor and baritone (`designs.cc:1374-1377`: `58, 86` and `58, 87`). The palm-key
holes for E6, F6 and F#6 are in the hole table (`designs.cc:1160-1163`), but no fingering uses them. With `-play`, an
alto line reaching written F6 (sounding Ab5) is folded down an octave without warning: "3 over its compass ... folded
down by octaves" (altotop.mid). Every Selmer since the 1950s has high F, and modern instruments have F# *(to check)*.
Jazz players go into altissimo as a matter of course. "Bring the three palm notes in first, then the front-F
altissimo. The bore you have will speak them."

**2. The repair technician: "Your baritone's bottom notes jump to the octave."** In `-seq` at v64, sounding D2 (written
B3) has H2 **+28.6 dB** and H4 +27.5 dB over the fundamental. C#2 has H2 +14.9 dB. With `-play` at v90, D2 still has
H2 +10.9 dB. The ear hears D3. The settled pitch on the low notes is sharp: C#2 +21..+26 c, D2 +22, E2 +24, F#2
+11..+13. Attacks are slow: C#2 at v100 takes 420 ms to reach 90 % of its level, and Eb2 at v80 takes 416 ms. A good
baritone's low Bb–D speaks within 100 ms when the pads seal *(to check)*. Soft attacks also slide in from far below:
alto C#4 at v20 is −245 c at 20 ms, −453 c at 50 ms, and takes 155 ms. The soprano's sounding Bb5 starts in the wrong
state (−378 c at 20 ms, +641 c at 100 ms), and so does the alto's sounding E5 (written C#6: −347 c for 50 ms). The
technician: "On a real horn I would look for a leak at the low-C# and Bb pads. Here the leak is in the calibration."

**3. The Harlem tenor: "A ballad with no vibrato is not a ballad."** We split the tenor ballad's long notes into
quarters (`ballad_tenor_solo.wav`). The pitch swing of a held Bb4 climax (2 beats, v100) is 13 / 9 / 12 c peak to peak
over the first three quarters. The closing Eb4 (3 beats) swings 5 c. The rate is a reasonable 5–6 Hz, but the depth is
±2–4 c. On the alto, the climax E5 reaches ±14 c, and every other note stays at ±2–4. Hawkins and Webster used a wide,
slow, late vibrato on long ballad notes, roughly ±20–40 c *(to check)*. The notes already know this: "Try: by style
(section 8): wide, slow and late in a ballad" (`Vibrato.md:374`). He adds: "There is no growl. The flutter tongue is
there (`windplayer.h:111`), but nothing in a file can reach it on a sax: CC1 turns into flutter only for the
harmonica, timpani, electric pianos, fretless and vibraphone (`midifile.cc:10678-10683`). There is no fall-off at a
phrase end either; `reedplayer.cc` has the scoop and nothing going down." The swing line had its own problem: the
director read it as "Baroque, terraced dynamics" and as a jazz band with 36 % swing in the same log (`swing_alto.log`).

**4. The saxophone maker, on mouthpieces.** The model has one mouthpiece per saxophone, the chamber in the first
50–62 mm of the bore table (`designs.cc:1158`, alto: 12.4 -> 14.1 -> 11.6 mm). A classical player in the French
tradition plays a large-chamber mouthpiece. A jazz or rhythm-and-blues tenor plays a high baffle, which adds a 2–4 kHz
formant *(to check)*. The director knows the style, but the mouthpiece never changes with it, and there is no
`baffle` anywhere in `src/`.

**5. The recorder maker: "Velocity on a recorder is a fader."** This is the main objection to the duct and edge
flutes. In `-play` with velocity at full weight, five instruments keep their timbre and pitch while their level moves
25–27 dB:

| instrument (GM) | level v20 -> v127 | centroid / f0, v20 -> v127 | pitch, v20 -> v127 |
|---|---|---|---|
| alto sax (65), for contrast | −57.2 -> −29.2 dB (28 dB) | 3.51 -> 5.50 | −15 -> 0 c |
| recorder (74) | −34.0 -> −7.4 dB (26.6 dB) | 1.19 -> 1.19 | +1 -> +1 c |
| whistle (78) | −38.0 -> −12.9 dB (25.1 dB) | 1.14 -> 1.14 | 0 -> 0 c |
| ocarina (79) | −47.4 -> −21.0 dB (26.4 dB) | 1.47 -> 1.44 | +1 -> 0 c |
| shakuhachi (77) | −41.6 -> −14.9 dB (26.7 dB) | 1.19 -> 1.15 | −3 -> −4 c |
| pan flute (75) | −41.0 -> −16.2 dB (24.8 dB) | 1.36 -> 1.29 | +2 -> +1 c |

The physics is present underneath. In `-seq`, harder breath on the alto recorder raises the centroid from 1.12 to
1.45 x f0 and lifts H3 from −15.5 to −5.7 dB, but it also raises the pitch by **+51 c** (−21.8 -> +28.7). The ocarina
rises **+75 c** and the whistle +42 c. The project took the safe road: velocity is gain, the breath is fixed
(`midifile.cc:184-187`, "their maps flat"), and the problem is listed as open (`weaknesses.md:314-317`). The maker: "A
real treble has perhaps 10–12 dB from piano to forte *(to check)*. A player shades holes, or uses alternative
fingerings, to hold the pitch while the breath changes the colour. Give the player that: breath for colour, shading
for pitch, gain for the rest." The oboist agrees: "This is the same complaint we made about the flute, in a different
dress." He adds that long notes in the Baroque test stay flat within 0–2 dB (no messa di voce), and that the 16th run
was slurred (joins 0 to −1 dB) although the director printed "articulation: detached". The soprano recorder was chosen
for an F major line in F5..C6. A Baroque player would take the treble (alto), the instrument this literature was
written for. `recorders.cc` takes the first instrument whose compass fits.

**6. The recorder maker, on vibrato.** In the Baroque reading the long notes carry breath vibrato (±4–6 c). The finger
vibrato, flattement (a hole shaded, the pitch going only flat), is the period ornament, and it is not built: "try ... the
finger's vibrato ... flat only" (`Vibrato.md:384`; also `:388` for the whistle). The oboist: "Breath vibrato as an
ornament is defensible for Hotteterre's time. Flattement is not optional."

**7. The shakuhachi maker and the honkyoku player: "It is too clean, and it tongues."** The steady noise share is
−29 / −31 / −32 dB at v40 / 90 / 127. That is the concert flute's level (−31 / −30 / −28), and it falls as the breath
rises. Honkyoku lives on breath: muraiki, the explosive rush at forte, and the sawari of tone colour between pure note
and wind. "Louder must mean more wind, not less." The player's articulation is the transverse flute's: `player.cc` has
only two shakuhachi branches, the head vibrato (`:562`) and the head's reach (`:866`). Honkyoku does not tongue. Notes
are separated by finger strikes (atari, oshi) and by breath. In our line, two attacks started −235 c below the note
(F4 and D5) and one started +117 c above (G4) within 10–40 ms. These are not the shapes a player makes: an atari is a
short dip from a struck hole, and a meri-to-kari rise is slow and deliberate. The maker also notes that D#4 and E4 share
the fingering `"xxxxh"` (`designs.cc:735-736`), with the lips making the difference. That is acceptable for a
semitone of meri, but nothing in the score can ask for meri or kari as gestures (`Kind::kEndBlown` exposes no such
cue). Still missing: koro-koro, tamane (flutter, which exists in `windplayer.h` but is not reachable from a file), the
meri-kari pitch swell, and suri-age.

**8. The nai player: "My instrument is diatonic."** The pan flute has 49 chromatic pipes, C3..C7 (`designs.cc:826-931`).
On a nai the semitones are made by tilting the pipe, which makes them softer and darker. That tilt is the expressive
heart of the instrument (research/panflute.md:124, :219). Here every accidental is as bright as a natural note. "Give me
the diatonic rows, and the tilt as the way to the chromatic notes. Then my doina sounds like a doina." The octave leap
E4->E5 in our test was a clean jump with no pipes in between. That is correct as written, because the run comes only
when a glide is asked for.

**9. The siku player: "Where is my partner?"** The siku is played in pairs, ira and arca, two rows hocketing one melody
between two players, in tropas of many pairs, breathy and with a golpe (a hard chest-pushed attack). The research notes
plan "one instrument for both styles" (research/panflute.md:293). Nothing for siku is built: there is no `golpe`,
`siku`, `ira` or `arca` in `src/`, and no hocket. "Without the pair it is a nai with a cold."

**10. The Irish whistle player: "The cuts vanish when you play a tune."** In `-seq` the cut is there (+240 c, 16 ms).
In `-play`, on the same repeated notes of a reel (F#5 F#5, A5 A5, F#5 F#5), we measured **0 of 3** cuts, with or
without the director (`whistle_reel.wav`, `whistle_reel_nd.wav`). The cut needs the same `Player` to see the note again
within 40 ms (`player.cc:336-341`). The file player's "2 voices for their tails" probably gives the repeat to the other
voice *(to check in the code)*. The director also read the reel as "Baroque, terraced dynamics" with "final rit. over 4
quarters (−12 %)", which no reel has. Irish players cut and tap between different notes, not only on repeats. Rolls and
cranns are the music's grammar, and there is a whistle in D only (`designs.cc:676`), with no C whistle and no low
whistle.

**11. The Hungarian bassist on the ocarina.** "The quietest-sounding instrument here hisses the most." The ocarina's
steady noise share is −15.7 dB at every velocity. Above 4 kHz the energy is −15.6 dB of the total, nearly all of it
inharmonic. That is 6 dB more than the pan flute (−22 dB) and 20 dB more than the recorder (−36 dB). A good ceramic
ocarina is known for a nearly pure tone *(to check: hiss perhaps −30 to −40 dB)*. Its held E5 also wobbles 3–5 c and
swells 2–3 dB after the attack (`-seq`, "over" column). Its compass is one alto C, A4..F6 (`designs.cc:773`). There is
no soprano or bass ocarina and no double-chamber instrument for range.

**12. The timpanist-acoustician, on the code.** The reed player seeds its streams with
`familySeed((uint64_t(s) << 32) | 4242, Stream::kReedPlayer, s)` and `... | 5151, Stream::kReedScoop` (`reedplayer.cc:119-120`).
The flute player uses the same `| 4242` (`player.cc:352`). `familySeed` keeps the hand-composed value for seats s < 8
(`rng.h:59`). In every ordinary piece, then, the first eight seats run on a seed composed as `(tag << 32) | s`, which
CLAUDE.md forbids. Seats are unique within a render, so there is no live collision, but the rule is broken in the most
common case.

**The Seoul-born cellist, from the studio.** "The saxophones are the most finished thing in this chapter. Each of the
pipes has its physics right but plays every velocity as a fader. If I had one day, I would spend it there, because
every GM file with a recorder or pan flute part is heard through that."

### Ranked improvements, most audible first

1. **Breath for colour on the duct and edge flutes (recorder, whistle, ocarina, shakuhachi, pan flute).** Velocity
   should move the breath, so that the centroid and chiff move with it. The pitch drift that comes with the breath
   should be cancelled the player's way, by shading and by alternate fingering, and the gain should do only the rest.
   *Check:* `velplay.py` gives a centroid change of 1.2–1.4x from v20 to v127, a pitch spread under ±5 c, and a gain
   share under 15 dB.
2. **The saxophone's top: written E6, F6, F#6 on the palm keys, then altissimo to about written A6, with no folding.**
   *Check:* altotop.mid logs no fold, and the pitch is within ±10 c on E6–F#6.
3. **The baritone's low notes: no octave jump, and quicker speech.** *Check:* in `-seq` and `-play`, sounding C#2–F2
   at v40–110 have H2 under H1 + 6 dB, settle within ±8 c, and reach 90 % of their level within 120 ms. Re-run the
   soprano's Bb5 and the alto's E5 for wrong-state starts with the attack matrix (`tools/attacks.py`).
4. **A jazz ballad vibrato on the saxes: wide, slow and late (±20–30 c at ~5 Hz from 40 % of the note).** Add the
   growl, reached by CC1 or a director's cue on an accent in a blues or R&B reading, and add falls at phrase ends.
   *Check:* `notes.py` on ballad_tenor gives ±20 c or more on the last half of long notes. The growl shows as 25–40 Hz
   sidebands in the spectrum.
5. **Whistle cuts in `-play`**, and cuts and taps between different notes, with rolls on long notes in a reel or jig
   reading. Stop reading a reel as Baroque (no rit.). *Check:* `whistle_reel.wav` has 3 of 3 cuts (a blip of 150 c or
   more lasting 15–30 ms), and the log names no Baroque style.
6. **The shakuhachi's breath:** a noise share that rises with dynamics (muraiki), articulation by atari and oshi instead
   of the tongue, and meri-kari as a gesture. *Check:* the noise share goes from −30 to −18 dB at v127. A repeated note
   shows a 20–40 ms dip of a semitone or more instead of a silence. There are no onset excursions over 100 c except
   deliberate ones.
7. **The nai's diatonic rows, with the tilt for the accidentals** (darker and about 3 dB softer), and the **siku pair**:
   ira and arca hocket, golpe, a breathy tropa. *Check:* the accidentals' centroid sits below that of the naturals on
   either side. A siku file assigns alternate notes to two seats.
8. **Baroque recorder practice:** flattement on long notes in a Baroque reading, messa di voce by breath with shading,
   tongued 16ths when the director says "detached", and the treble recorder preferred for Baroque lines that fit it.
   *Check:* `longnotes.py` shows a one-sided pitch dip of 10–30 c at 4–6 Hz and a +3 dB swell, the run's joins dip
   below −10 dB, and the log says "alto-recorder".
9. **The ocarina's hiss down 15 dB or more, and its swell and wobble steadied.** *Check:* the noise share is under
   −30 dB, the wobble under 1.5 c, and the post-attack overshoot under 1 dB.
10. **A mouthpiece by style** (a large chamber for classical, a baffle for jazz, rock and R&B), chosen by the director.
    *Check:* the 2–4 kHz band rises 4–6 dB in a jazz reading against `-style classical` on the same note.
11. **The seeds:** retire the `(s << 32) | 4242/5151` legacy values (`reedplayer.cc:119-120`, `player.cc:352`) in
    favour of `streamSeed`. *Check:* `make seedaudit && tools/seedaudit.py`, and a grep for `<< 32) |` in those files
    returns nothing.


## Instruments of the world's traditions

*Sitar, banjo, shamisen, koto, kalimba, bagpipe, fiddle (GM 111), shehnai, duduk, shawm, hammered dulcimer, steel
drums, marimba, vibraphone, music box, taiko.*

The board's guests were invented for this chapter, as the board is: a sitar maker from Kolkata who has filed jawari
bridges for forty years, with a Hindustani sitarist of a gharana family; a shamisen and koto maker from Tokyo and a
koto player born into a hogaku household; a Highland pipe maker from Glasgow; an Armenian duduk player; a pan tuner
from Port of Spain; a marimba builder from Quetzaltenango; a Zimbabwean mbira player; an Appalachian old-time banjo
player and fiddler; a taiko maker from Osaka. The guests led the discussion and the five board members commented.

**Method.** We used the frozen binary, `-room dry`, 48 kHz, and `PJ_PLAY_VELMEDIAN=127`. Each test was a small MIDI
file written with Python: single notes at velocities 40/80/120, a ten-note scale with every note rendered alone, and
idiomatic phrases (a lament, a reel, a hirajoshi phrase, a Yaman-like phrase, a pipe tune). We measured with
numpy/scipy. Pitch came from a peak or a harmonic sum, level as RMS in dB, brightness as the spectral centroid, and
decay as band T60. The renders, MIDI files and scripts are in `review/round2/world/`. The machine was heavily loaded,
so the tests are short. Facts recalled from memory and not checked are marked "(to check)".

### What convinces

**The sitar's jawari is a real contact, and it blooms.** The main string runs over three contact patches on a curved
bone bridge (src/modalinst.cc:574-608, a gap of 0.6 x^2 per metre). On F#3 at v80 the centroid is 1065 Hz in the first
5 ms, rises to 2028 Hz at 0.3 s, then falls to 1113 Hz at 1 s and 873 Hz at 2 s. That is the "bloom" a jawari maker
files for: the buzz rises after the attack, then sinks back. The maker was pleased to see the depth of the curve as a
knob (`PJ_JAWARI`) rather than a filter. Sa follows the piece: the log prints "the sitar's Sa on C#, the piece's C#
the Sa", and F to A are taken as Pa with Sa a fifth below (modalinst.cc:584-596). Tension is scaled by r^2 so that the
strings stay the same strings. Meend goes up only, as a pull: a two-semitone wheel bend measured +4, +26, +108, +168
and +200 c over one second, and stayed there. Strokes alternate da and ra, ra 2.5 dB lighter (modalinst.cc:1966-1978).
Krintan pull-offs and hammer-ons are in the left-hand code (modalinst.cc:1882-1890). Across a C# scale every note was
within +1..+4 c.

**The koto player's reading of the part.** The kotoplan sets the thirteen ji for the piece, presses behind the ji
(oshide, ato-oshi, oshi-hanashi) and assigns the three tsume by role (src/kotoplan.h). Each string's length comes
from 147 N and 1.2 g/m. The pluck is at the far end from the ji. The body has Coaldrake's 84/100 Hz and Ando's
132/181/211 Hz. Played alone, the scale notes measured -11..+11 c, and a two-semitone bend reached +202 c.

**The shamisen's bachi and sawari.** The skin is hit a moment after the string, scaled by the stroke: none under
about v32, and 1 ms after the string at v96 (modalinst.cc:1986-1996). The sukui upstroke and the suri slide are built
(1885). The first string lies on a sawari ridge. Kokubun's skin mode (151.7 Hz) and frame modes are in the body. The
attack brightens from 421 Hz (v40) to 547 Hz (v120).

**The Highland chanter is tuned just and never tongued.** Rendered without drones, the held chanter notes measured
G4 -4, A4 0, B4 +4, C#5 -14, D5 -2, E5 +2, F#5 -16, G5 -4 and A5 0 c. That is exactly the 16:9, 9:8, 5:4, 4:3, 3:2
and 5:3 table (src/calibrate.cc:1448-1460). A tune with no drones written gets A3 and A2 drones added
(midifile.cc:2533-2573). A repeated note is split by a 30 ms high-G gracenote and never tongued
(reedplayer.cc:247-259). The pipe maker: "Someone has listened to a chanter against its drones."

**Instruments that know they have no dynamics.** The shawm's level moves only 3.0 dB from v40 to v120 (-29.1 to
-26.1 dB): the pirouette leaves the lips almost nothing to do. The music box moves 4.4 dB, which is right for a
mechanism. The music box tooth has the clamped-cantilever ratios 1 : 6.27 : 17.5 : 34.4. Its 6.27 mode is -28 dB in the
first 10 ms and gone by 30 ms, after a broadband pin tick (bars.cc:772-818).

**The steel pan's bloom is the measured nonlinearity.** Monteil's quadratic couplings are in (modalinst.cc:962-985). On
G4 at v120 the octave rises from -18 to -14 dB between 20 and 80 ms while the fundamental falls. That is the
energy exchange tuners call the note "opening". The bloom grows with the stroke: the centroid at 0.3 s is 456 Hz at
v40 and 710 Hz at v80. Across C4..E5 the notes measured -3..0 c. Long notes are rolled (`PJ_PAN_ROLL`, approved
2026-12-05). There is a lower pan for E3..B3 with a softer, fatter stick.

**The taiko is a measured drum.** Its modes follow Suzuki's 48 cm nagado-daiko, including the two-head split
(0.975 / 1.059). The decays are the recipe's: T60 2.56 s for the in-phase pair and 1.40 s for the radiating monopole,
against 2.5 and 1.35 in the table. The fundamental is measured, not assumed.

**Mallets.** The vibraphone's motor is planned like a player's (the log: "the motor shimmer 1.16 Hz from bar 1 ...
a solo"). It measured 1.22 Hz with a 12 dB swing. The marimba brightens properly with velocity: its attack centroid
is 311, 445 and 610 Hz at v40/80/120. The kalimba's tine ratio measured 5.90 (Chapman's 5.3..6.8). Its fundamental
T60 is 2.45 s and the overtone's 0.39 s.

### The guests' objections

**The Hindustani sitarist: "The tarafs are tuned to a Western scale, and the piece is read as Mozart."** The 13
tarafs are tuned to the major scale, or to the minor scale with a raised 7th (modalinst.cc:611-628), never to the
raga. A Yaman phrase (tivra Ma, G over C#) leaves G unmatched while F#, shuddha Ma, rings in sympathy. Yaman avoids
that note. There is a raga table with shruti tunings (sing_hindustani.h:13-15), but it is switched on only by words in
the file's names or Hindi lyrics (sing_hindustani.cc:153-170). A sitar part (GM 105) with a drone on Sa does not count
as a sign of the tradition. The director's log on our 25-note phrase reads: "Classical, hairpins to each phrase's
climax ... final rit. ... ornaments: 5 cadential trills". That means Western trills written into an alap-like line,
and the tuning stays equal-tempered (the scale measured +1..+4 c on ET). The maker added that the chikari are
modelled (C#4, C#5) but nothing strikes them: no jhala.

**The shamisen and koto maker: "The low string's fundamental is not where its harmonics are."** We rendered each
shamisen note alone. C3's strongest partial, its fundamental, sits at -83 c, while its 2nd-6th harmonics sit at +5..+32
c. D3's fundamental is at -125 c, and E3's and F3's peaks also wander (+36, +17). From G3 up, every partial lies
within +2..+9 c. This fits the skin's 151.7 Hz mode (Q ~50, modalinst.cc:703-708) pushing the nearby string modes
apart. On the instrument the koma is light and the skin damped, so the string keeps its pitch. A harmonic-sum pitch
puts C3 at +32 c: the ear hears a sharp note over a flat boom.

**The shamisen player (from the koto side): "My wheel does nothing."** A two-semitone wheel bend on a held C4
measured +4, +10, +10, +8 and +6 c. It was ignored. The bend code reads the wheel for the shamisen
(modalinst.cc:2429), but `slideMeans` (zahfa.cc:16-20) lists the koto, fiddle and sitar and not the shamisen or
banjo. The wheel is the only way a file can write suri or the tsugaru shamisen's pitch slides.

**The koto player: "You tune the koto into a piano."** On our 20-note phrase (hirajoshi on D with chromatic passing
notes) the plan chose "the ji set ... C4 C#4 D4 Eb4 E4 F4 G4 Ab4 A4 Bb4 C5 C#5 D5; 0 % of the notes pressed". That is a
chromatic octave and a half instead of a choshi with oshide for the few foreign tones. The press, its slight slide and
its tighter tone are the koto's voice in exactly those notes. The plan minimises presses (kotoplan.h:1-14) and so
avoids the instrument's character. In a separate test a koto note bent to +204 c held to 2.8 s, then fell back to +4
c at 3.4 s while the wheel was still at full. The press was let go early (to verify).

**The Highland pipe maker: "A = 440 is not a Highland pipe, and the pipe has no dynamics."**
- The chanter's A4 measured -0.1 c from 440 Hz. A modern Highland chanter's low A is about 470-480 Hz, nearly B-flat
  (to check). Every pipe-band recording sits a semitone sharp of this render.
- The tune at v40 was 15.9 dB quieter than at v120 (-43.2 against -27.3 dB) with the same centroid (3095 Hz).
  `velgain_data.h:12` gives the bagpipe a velocity curve of -35 to +5 dB, a fader on an instrument whose bag has a
  single pressure. The reed already ignores velocity (reedplayer.cc:248), so this is the -play table.
- High A measured -40.0 dB against -28..-31 dB for the other notes, 9-10 dB down. On a good chanter high A is strong.
- There are two drones (A3, A2). The instrument has three: two tenors and a bass (MANUAL.md:1806).
- The only gracenote is high G (or E from high G/A). There are no doublings, throws on D, grips, taorluaths or birls,
  which are the grammar of piobaireachd and light music.

**The Armenian duduk player: "Nobody can ask for me."**
- The duduk is in `designs.cc:268-307` but is not reachable from a MIDI file. `-play` with `-inst duduk` played the
  oboe (the log: "calibrating the oboe"). Only `-reinstrument oboe=duduk` or `-seq` reaches it, and a track named
  "Duduk" is not read (midifile.cc:684 lists GM programs only).
- When reached, the lament was read as "Romantic, hairpins to each phrase's climax". Vibrato was placed on 2 of 18
  notes. The final 4-beat D4 measured a 6.6 c spread (no vibrato), and a mid-phrase E4 18-23 c.
- The duduk's long note lives on a slow, deep lip vibrato and on falling "sobs" into the next note. Neither is a rule
  here.
- E4's spectrum peaks at the 7th harmonic, with the fundamental -12 dB under it, and the centroid is 2.6-2.9 kHz. The
  player expects the low harmonics to lead in the instrument's warm, covered sound (to check against recordings).
- The dam, the second duduk holding the tonic with circular breathing, has no counterpart here: the bagpipe's drone
  machinery is not offered to the duduk.

**The sitarist on the shehnai: "Where is the meend?"** The shehnai's lament was also read as "Romantic". Its long notes
had no vibrato, which is right (a 2.3 c spread on the final F4), but nothing else either: no meend between notes and
no kan grace. It is the only Indian reed in the set and plays like a straight oboe. Its velocity range is 16.6 dB
(-35.8 to -19.2 dB) and its centroid hardly moves (3218 to 3360 Hz), so the dynamics again act as a fader.

**The old-time fiddler: "That's not a reel, that's Corelli."** A 48-note D reel at 110 bpm was read as "Baroque, a
bowed solo: hairpins to each phrase's crest ... agogic accents ... runs leaning onward". The fiddle is the violin
model under another name (instruments.cc:124). There is no old-time manner anywhere in the code: no shuffle (Nashville)
bowing, no open-string drones or double stops added to a single line, and no cross-tuning (AEAE, GDGD, ADAE) of the
open strings. The director only knows Baroque, Classical and Romantic bowing. The banjo is better served: its plan
counts rolls, melodic phrases and clawhammer (banjoplan.cc:82, 247).

**The banjo player: "The open strings ring flat."** After a picked D4 at v80, open-string sympathetic peaks appear at
145.0 Hz and 193.4 Hz: D3 -21 c and G3 -23 c, against 146.8 and 196.0. At 0.8 s the 145 Hz ring is the strongest
component, -52 dB from the attack while the played note has fallen to -73. Switching off the tension modulation
(`PJ_BANJO_TENSION=0`) changed nothing, so the cause is elsewhere: probably the head's 277 Hz, Q 3 mode loading
undriven strings that the calibration never tunes (to verify). Measured by harmonic sum, the played notes were in tune
(+1..+4 c).

**The mbira player: "A kalimba is not an mbira, and this is not even a kalimba."** The model is a chromatic 16-tine
kalimba "retuned per key" (modalinst.cc:767-790). Each key's pitch is set exactly to equal temperament (-3..+1 c on
our scale). There are no buzzers: no machachara bottle caps or shells, the sound that defines mbira dzavadzimba,
nyunga nyunga and the karimba. There is no deze gourd, and no instrument's own tuning (each mbira has its own
non-equal tuning, to check). Neither the 22-28-key layout nor kushaura/kutsinhira interlocking is known. Among the
plucked instruments, the kalimba's attack brightens the most with velocity (centroid 599 to 824 Hz), and the tine and
box physics are sound.

**The pan tuner: "Mostly right; the third partial is a tuner's choice."** Every tenor note's third mode sits at 4x
the fundamental (modalinst.cc:495-503: 1, 2, 4, 4.8, 5.85, 7.7). Tuners set the low notes' third partial to the
twelfth (3x) and the higher ones to the double octave (4x), or leave it free (to check). He also noted that the
first 5 ms are no brighter when struck harder: the attack centroid was 570, 526 and 491 Hz at v40/80/120. The
brightness of a hard stroke comes only through the bloom, while a real stick's short contact also lifts the upper
modes at once.

**The marimba builder from Quetzaltenango: "No charleo."** The marimba (bars.cc:325-355) is the concert instrument
with tubes: 1 : 3.92 : 9.24, measured C4 0.995 : 3.933 : 9.23. The Guatemalan and Chiapas marimba's voice is the
charleo, a membrane over a hole near the foot of each resonator box, buzzing with the note. Nothing in bars.cc
buzzes. The marimba de tecomates (gourds) and the marimba doble, three or four players on a six-octave frame, have no
counterpart. The C4 fundamental is also a doublet, 0.987 and 1.003 (about 4 Hz apart, the bar against its tube), and
measured note by note the fundamental peak moved -17..+15 c (to verify whether that is the coupling or the tube
tuning).

**The taiko maker: "One stroke, one drum."** There is only the centre stroke (don) on one size of drum
(modalinst.cc:2120-2135). There is no ka (the bachi on the rim, the kara), no damped stroke, no shime-daiko or
okedo, and no kiai. The code says "a hard hit stretches the head: up to a semitone sharp at first", but at v120 we
measured 7-8 c (-36 c at 50 ms against -44 c late). The centroid moves from 140 to 175 Hz between v40 and v120. A
strong don's crack is missing, and so is the glide that the code promises.

### The board's comments

The **concertmaster** found the fiddle objection the most painful: "Our violin in this program is a Baroque player.
Hand it a reel and it puts on a periwig." The **oboist** sided with the duduk player. The reed models are excellent:
the shawm's 3 dB and the bagpipe's just intonation are the best period-practice tuning in the program. But an
instrument that cannot be named from a file does not exist for users. The **timpanist** checked the taiko's split
modes and decays against Suzuki and was satisfied. He disagreed with the taiko maker about the glide: 7 c may be right
for a heavy cowhide at a moderate stroke, and "a semitone" should be measured, not promised. He wants the comment or
the number corrected, one way or the other. The **Hungarian bassist** agreed with the banjo and fiddle players: "In a
village band the drone is not an effect. The fiddler drones because the tune lives on it." The **Seoul-born cellist**
placed the shamisen's low string first. In a mix, a fundamental 80-125 c from its own harmonics reads as an
out-of-tune bass. She also noted that the bagpipe at A = 440 will clash with every sample library tuned to real pipes.

The **sitar maker** and the **timpanist** disagreed about the tarafs. The maker wants them tuned to the raga. The
timpanist argued that without a raga recognised, a major/minor guess is a fair default. Both agreed that the raga
recogniser exists and should listen to the instruments as well as the words.

### Ranked improvements, most audible first

1. **Let the sitar, shehnai, tanpura-like drones and Sa-centred melodies call the raga reader.** A sitar or shehnai
   part plus a drone or bass resting on one pitch class should trigger `readRaga` (sing_hindustani.cc:153-170). Then
   tune the tarafs to the raga's notes (modalinst.cc:611-628) and give the piece its shruti tuning. Keep the Western
   ornaments (cadential trills), hairpins and final ritardando off. *Verify:* the Yaman phrase's log names a raga; the
   tarafs include G, not F#; the director's line has no "cadential trills"; Ga measures the raga table's cents, not
   ET.
2. **The shamisen's low string in tune.** Reduce the coupling to the skin's 151.7 Hz mode for the string, keeping it
   for the radiation, or detune the skin. *Verify:* rendering 48..53 alone, the fundamental peak lies within ±10 c of
   the harmonic-sum pitch (now -83/-125 c against +5..+32).
3. **The bagpipe as a pipe.** Use chanter A ≈ 475 Hz (to check; a knob `PJ_BAGPIPE_A`), no velocity curve for the
   bag (velgain_data.h:12), three drones, and high A brought up to the others. *Verify:* tune level v40 = v120 within
   1 dB; A4 within 5 c of the chosen pitch; drones A3, A3, A2; high A within 3 dB of E5.
4. **An old-time manner for the fiddle (and banjo) in a string band.** Shuffle bowing, an open-string drone under
   notes that allow it, cross-tunings chosen by the tune's key (A: AEAE; D: ADAE), little or no vibrato, and no Baroque
   reading when the banjo plan has found a string band. *Verify:* the reel's log no longer says "Baroque"; the
   rendered reel has double stops (two simultaneous f0s) on a measured share of notes.
5. **The wheel on the shamisen and banjo.** Add them to `slideMeans` (zahfa.cc:16-20). *Verify:* a two-semitone wheel
   bend on shamisen C4 reaches +200 ±5 c, as the sitar and koto do.
6. **The duduk reachable and in its idiom.** Map a track named "duduk" (and English horn or oboe parts in a piece the
   director reads as Armenian) to the duduk, give long notes a deep slow lip vibrato and sobbing drops, and add a dam
   drone (the bagpipe drone machinery, on a cylindrical reed pipe). *Verify:* `-play` of a file whose track is named
   "Duduk" prints "calibrating the duduk"; held notes over 1.5 s show 20-40 c vibrato at 4-6 Hz (to check against
   recordings).
7. **Mbira buzz and tuning.** Add a machachara rattle (a contact on the soundboard, as the jawari is), a deze resonator
   option, and a per-instrument non-equal tuning drawn once from `Rng`/`streamSeed` with a recorded seed. *Verify:*
   noise in 2-6 kHz following each tine's envelope, about 15-25 dB under the tine (to check); tuning spread measured.
8. **Charleo for the Guatemalan and Mexican marimba.** Add a buzzing membrane on each resonator, chosen by the
   director for Latin American pieces, as the charrasca is for the triangle. *Verify:* the band 1-4 kHz rises with
   the fundamental's amplitude (a nonlinear buzz), and is absent at pp.
9. **The koto plan: prefer a traditional choshi with oshide for the few foreign tones** whenever the presses stay under
   a share (say a fifth of the notes), and hold a press as long as the wheel says. *Verify:* the hirajoshi phrase's log
   shows a hirajoshi-like ji set and "15-20 % pressed"; a wheel-held press stays at +200 c to the note's end.
10. **Taiko: ka on the rim, a damped stroke, the hard stroke's glide as written or the comment corrected.** *Verify:*
    v120's first 50 ms within the stated sharpness; a ka key with a centroid above 1 kHz.
11. **Steel pan: per-register third partial (3x low, 4x high) and a stick contact that brightens the first ms with
    velocity.** *Verify:* the attack centroid rises from v40 to v120 (now falls 570 to 491 Hz).
12. **Banjo open strings: tune the undriven strings with the calibration's body loading.** *Verify:* the sympathetic
    peaks at 145/193 Hz come within 5 c of D3 and G3.
13. **Highland gracing: doublings, throws, grips and taorluaths from note patterns,** at least for repeated notes and
    phrase starts. *Verify:* the gracenote count and its pitches in a rendered 2/4 march.


## The drum kit and hand percussion

**Guests.** A drum maker who also works as a drum tech (shells, heads, tuning); a cymbal smith; a New York jazz
drummer; a Havana-born conguero; a Bahia-born samba percussionist; an Egyptian darbuka player; a Detroit techno
producer, for the machines. The guests lead and the board comments. The panel cannot listen, so every figure below
comes from short dry renders (48 kHz, `-room dry`, `-volume -10` to keep the limiter out, `PJ_PLAY_VELMEDIAN=127`)
with the frozen binary, measured with numpy/scipy. Each GM drum key was struck at velocities 24/48/80/112/127,
Standard kit unless named. Two more renders were made: a jazz drums-and-walking-bass file at 120 and 200 a minute,
and a son figure (clave, tumbao, campana, martillo) at 100. A velocity census was taken of the owner's MIDI
collection: 2239 files with drums, from /home/jyrki/Music/midi and /home/jyrki/midifiles. Work files are in
`review/round2/drums/`. Figures recalled from memory and not checked are marked "(to check)".

### What convinces

**The kit is tuned, and the log tells the truth.** The director printed "the toms C2 F2 Bb2 C3 Eb3 Ab3, the kick
C2" for the Standard-kit test. The measured strongest partials 30–400 ms after the stroke are 65.2, 87.2, 116.5,
131.1, 155.3 and 208.0 Hz, all within 6 cents of those notes (FFT bin ±10 c at C2), and the kick is at 65.2 Hz.
The drum tech: "That is a kit somebody tuned to intervals, not to 'whatever sounds fat'. Most studio kits never get
this far." A hard stroke bends the pitch the right way. The floor tom goes from 65.2 Hz at v24 to 68.8 Hz at v127
(+93 c), a tension glide that is clear at ff and absent at pp, as on a real floor tom.

**Velocity spans are realistic.** From v24 to v127 the peak level rises by 25.4 dB on the stick snare, 22.5 dB on
the kick, 23–31 dB on the toms, 24.8 dB on the claves and 19.7 dB on the darbuka's dum (v40→v100). The kick also
brightens: its centroid over the first 30 ms goes from 92 to 174 Hz. The timpanist accepts these spans as the GM
curve the code says it follows (`research/stick_snare.md`, "Velocity 16 → 127: 31.3 dB").

**Long things ring long.** The cymbal smith measured band T60s (a slope fit from −5 to −35 dB):

| | 250–1000 Hz | 1–4 kHz | 4–16 kHz |
|---|---|---|---|
| crash 16" (49) | 4.5–6.4 s | 3.6–4.0 s | 2.0–2.7 s |
| crash 18" (57) | 5.0–7.4 s | 3.4–4.3 s | 2.2–2.5 s |
| ride 22" (51) | 3.9–4.6 s | 4.1–4.3 s | 2.2–2.3 s |
| splash 10" (55) | 1.8–2.3 s | 1.2–1.4 s | 0.8–1.0 s |
| china 18" (52) | 1.4–3.1 s | 1.3–1.6 s | 0.8–0.9 s |

Highs die faster than lows, and the splash and china are short. The crash's long low tail is the owner's choice
(`PJ_CYM_CRASHRING` 1.7, cymbal.cc:63-67). The surdo's open stroke (GM2 87) rings with T60 2.83 s at its 62 Hz
fundamental, which matches the 2.5 s the code cites (surdo.cc:33). The open triangle (81) is still above −40 dB
1.2 s after the stroke. The cuica (79) rises from 253 to 660 Hz within 0.35 s: a real thumb glide, not a sample.

**The ride swings.** At 120 a minute the measured skip note falls at 0.677 ± 0.027 of the beat (about 2.1:1), close
to the drummer's table in JazzDrumming.md:97. The skip sits 9 dB under its neighbours (the planned figure is
−6 dB plus the 2-and-4 accent of +1 dB), and the beat strokes scatter 2.5 ± 11 ms against the grid. At 200 the
planner drops 13 skips, as a drummer thins the figure at speed. The New York drummer: "The ratio is right for 120.
Leaving skips out at 200 is what we do. I would have asked for that."

**The 808 circuits behave like the machine.** The analog kit's timbre does not change with velocity: snare centroid
1084→1124 Hz, closed hat 7414→7446 Hz. That is correct, because the machine's accent is a level, not a stroke. The
kick sits at 57 Hz with T60 0.86–1.26 s and bends up on harder accents. Key 35 decays to −40 dB in 0.96 s against
0.46 s on key 36. The claves are a pure 2500 Hz tone, the snare's body is at 173 Hz, and the clap has its burst
(rise 13–26 ms). The Detroit producer: "The bridged-T kick is the thing. It booms and it bends."

### The objections

**1. The cymbal smith and the New York drummer: velocity 100 is a cliff on the closed hi-hat.** A closed hat (42) at
v100 or more is played "an accent: the shoulder on the edge" (hihatinst.cc:72-73). The measured result is a
different instrument:

| closed hat 42 | v24 | v48 | v80 | v112 | v127 |
|---|---|---|---|---|---|
| centroid, 200 ms (two takes) | 8450 / 7322 | 7436 / 8197 | 9715 / 9017 | **1813 / 2042** | **1789 / 1356** Hz |
| strongest partial | 12.1 kHz | – | 14.0 kHz | **715 Hz** | **715 Hz** |

The ride does the same at v112 or more: "an accent: the shoulder" near the edge (cymbal.cc:872). Ride 51 goes from
11.9 kHz centroid and −28.5 dB at v112 to 7.3 kHz, −22.8 dB, and a 444 Hz partial at v127. In the ride-only file the
same jump came at v120. The census makes this matter: of 677,960 closed-hat notes in the owner's files, **254,926
(37.6 %) are at v100 or more**, and 24,769 of 149,231 ride notes (16.6 %) are at v112 or more. Over a third of all
closed-hat eighths therefore play as a dark 715 Hz "chunk", and an eighth-note crescendo flips its timbre at one
velocity step. The smith: "A shoulder on a closed hat is thicker and louder, but it stays above 4 kHz. Plates clamped
together do not sing at 700 Hz." The drummer: "GM files are written at 100–127 because sequencer users never touch
velocity. Treat a constant 110 as the file's normal stroke, not as an accent." The cellist (studio ear) agrees: "On
every pop file I have mixed, a closed hat with a centroid under 2 kHz would be read as a mic fault."

**2. The drum tech: the stick snare is a dull drum, and it darkens as it is hit harder.** Octave bands of the first
150 ms at v112, in dB relative to the total:

| | 250 | 500 | 1k | 2k | 4k | 8k | 16k |
|---|---|---|---|---|---|---|---|
| stick snare (38) | −2.6 | −3.8 | −16.8 | −28.6 | **−31.6** | **−36.4** | −43.2 |
| brushed snare (38, Brush kit) | −11.4 | −4.9 | −7.8 | −8.9 | −6.9 | −9.9 | −23.9 |
| electronic-kit snare (38) | −2.4 | −10.1 | −15.6 | −13.0 | −9.3 | −9.7 | −20.2 |

The first-30-ms centroid is 340–360 Hz at every velocity. The share above 2 kHz falls from −20.0 dB at v24 to
−27.5 dB at v127. Key 40 shows the same: −20.0 → −26.3. A wired snare's buzz lives at 2–8 kHz, and a harder stroke
(shorter contact, more wire slap) should raise that share, not lower it. The stick-snare research note says
plainly: "nothing fitted to recordings of a stick snare" (research/stick_snare.md:181-182). Its own figure, centroid
391 Hz at v100 (line 167), is the measurement here. The same inverse trend appears on the toms (high tom 48: share
above 2 kHz −43.7 → −51.9 dB from v24 to v127), the high bongo (−26.5 → −36.5) and the high timbale (−30.9 →
−42.2). Only the kick and the agogo brighten as they should (agogo 67 centroid 1531 → 1609 Hz). The timpanist: "A
mallet that is harder at ff gives a brighter spectrum: Hertz contact time falls as v^-1/5. If the model's share
falls, something in the click or the wire coupling is not scaling with force."

**3. The Detroit producer: the 808's cowbell never plays from a file.** analog-kit lists 56 as its own cowbell
(drummachine.h, header). In a Program 25 file, however, the cowbell planner rewrites every key 56 into its own
stroke keys 104+ before the kit sees them (midifile.cc:2287-2313). The kit then routes those keys to the acoustic
cowbell (drumkit.cc:123). The log of the analog test confirms it: "drums 10: cowbell" as a separate part. So does
the sound: the measured 56 has a 472 Hz partial with T60 0.76 s and partials at 2.4–2.5 kHz, the acoustic bell's,
not the machine's two square oscillators (about 540 and 800 Hz, to check). The producer: "That bell is half of
early Detroit and half of Miami bass. Without it the 808 set is a lookalike." The producer's further asks: no
TR-909. Programs 24 and 25 are the only machines (midifile.cc:1928, drumkit.cc:100), so GS's Dance/909 set (to
check: Program 26 on the SC-88) falls back to the acoustic Standard kit. The machines also have no decay, tune or
tone controls reachable from a file. The Electronic kit's hats are the acoustic ones (GS-correct), so they inherit
the 715 Hz shoulder chunk at v100 (measured: centroid 8795 → 1334 Hz from v40 to v100).

**4. The Havana conguero: the slap is reachable only from the wrong keys.** The hand-drum player chooses a slap only
for a non-mute stroke (handdrum.cc:644). It does so only on beats 2 or 4 when the note is accented, and then only 60 %
of the time on the high drum (handdrum.cc:658-659). Key 62, GM's "mute hi conga", is forced to a mute
(handdrum.cc:570). Yet in the owner's files key 62 is the busiest conga key (58,364 notes, 45 % at v100 or more,
against 50,546 on 63), because it is where most sequenced tumbaos put the slap on 2. "The slap is the voice of the
conga. You take a file where the arranger wrote the slap on 62 at 110 and you give me a closed tone. And the closed
tone is not closed enough." The measurements bear that out. The open high conga's 451 Hz partial has T60 0.35–0.37 s,
and the mute 62 still rings 0.19 s at the same partial, half the open tone and not the dead "pa" of a palm-pressed
tone. The high bongo (60) is the opposite: its 523 Hz (0,1) partial has T60 0.04 s and the 864 Hz partial 0.10 s,
so the macho has almost no ring. The conguero also points at the tuning names. The code tunes the (0,1) mode to C4
and G3 (handdrum.cc:59), but the open tone a player tunes by is the (1,1): measured 451 and 313 Hz (A4, Eb4), a
tritone apart. "Tune the pair by the open tone, a fourth or a fifth (to check: the usual quinto–conga interval),
and say which mode you mean." The bongos measure 864/645 Hz, a fourth, which he accepts.

**5. The Bahia samba percussionist: the surdo's muted stroke vanishes.** At the same velocity (100), the muted stroke
(GM2 86) peaks 17.1 dB under the open one (87), and its 62 Hz fundamental has T60 0.40 s. The muted surdo on the
first beat is played with the mallet just as hard, the hand on the head choking the ring, not the attack: "you feel
it in your chest even when it is muted. Seventeen dB is a ghost note." The damping is a single factor on the batter
(`PJ_SURDO_MUTE` 12, surdo.cc:65-66) set before the stroke, so the hand takes the blow as well as the ring. He likes
the cuica's glide and the agogo pair (1480/988 Hz, a fifth). He asks for the cowbell's level to be steadier when it
stands in for a samba bell. The GM-key test gave −58.9, −44.8, −40.8, −36.5 and −28.0 dB peak at v24..127, a
13.9 dB jump from v80 to v127, and a 200-ms centroid wandering 1357/515/1039/1537/490 Hz as the planner chose
mouth, body, crown and mute. At v80 it sits 13 dB under the claves.

**6. The cymbal smith again: the ride is shorter than the crash, and its bell is not a bell.** The 22" thin jazz ride
holds 3.9–4.6 s in its lows, against 4.5–7.4 s on the 16" and 18" crashes. On the stand a big thin ride normally
outlasts a thin crash (to check). The ride was fitted to FluidR3's recording (cymbal.cc:74-81), while the crashes
were lengthened ×1.7 by ear, so the ear has lengthened one and not the other. The ride bell (53) has the same band
T60s as the bow (3.9 / 4.2 / 2.1 s) and nearly the same spectrum: centroid 8.4–9.2 kHz against the bow's
9.4–11.2 kHz. Its level is within ±1 dB of the bow's at v80 (−45.4 / −44.1 dB in the ride file), and it is 4 dB
softer at v120 (−39.2 / −35.1). "The bell is the loudest, most tonal place on a ride. That is why Latin players and
rock players use it: it cuts." The cup's gain is a fixed `bellGain *= 0.015` (cymbal.cc:173) "set so a bell stroke
is a few dB" over the bow, a figure the renders do not reproduce.

**7. The New York drummer: the planner misreads a feathered kick at 200.** In the 200 a minute render the kick (v28,
on every quarter) was logged as "0 % on it" and "48 bombs". At 120 the same notes were "feathered with the bass 48
times, 0 bombs". The bomb test (rideplan.cc:909-912) takes a stroke off the beat at or above the median velocity as a
bomb. At 200 the beat position `at[i]` evidently did not fall within 0.15 of an integer, so every feathered quarter
was pushed 5 ms early as a bomb. Only the timing moves, not the level, but "feathering is under the bass, not in
front of it." Outside the drums, the same jazz file made the director call the piece "Classical, hairpins to each
phrase's climax" and write "9 cadential trills" into the walking bass, though the next log line had called it jazz.

**8. The Egyptian darbuka player: a good dum and a soft tek.** The dum is right: the neck's 119 Hz with the head's
partials above, lifted at once. The tek's first 30 ms has a centroid of 1.16 kHz, with partials at 579, 825 and
1537 Hz and −20 dB within 42 ms. "On a cast-aluminium Egyptian darbuka the tek rings, metallic, well above 2 kHz (to
check). This tek is a little wooden, closer to a Turkish clay drum." The ka at v100 is 6.5 dB under the tek, which he
finds right. He asks for the sakka (65) to sound more like a choked crack: it measured a 539 Hz centroid and
−20 dB in 28 ms, darker than the tek.

**9. The drum tech: the hi-hat's foot and the first open stroke depend on what came before.** Pedal hat 44 at v24
peaked at −50.7 dB in one take and −36.4 dB in the next, depending on the stroke before it. The first open hat (46)
of a file, at v24, came out 12.6 dB louder than the v48 after it, in both the cymbal file and the hat-only file:
the foot is still travelling up as the stick lands. Plate state carrying over is physical, but a first open stroke
louder than a firmer one is not a choice a drummer makes.

### The board

The **concertmaster** asks whether a file's dynamics can be trusted at all, given a hat that changes instrument at
v100. The drummer's answer, to read velocity relative to the part's own median as the conga player already does
(`velMean_`, handdrum.cc:646), is the board's first recommendation. The **oboist**, from period practice, sides
with the darbuka player on the tek: "timbre is the dynamic in hand drums; a louder but darker tek is the wrong way
round." The **timpanist** holds that objection 2 is the most serious in physics terms: a whole family of struck
membranes whose spectrum darkens with force contradicts contact mechanics. He would test the click term and the
contact stiffness before touching any EQ. The **double bassist**, from village bands, likes the kick feathered
against the bass at 120 and defends the planner: "a mislabelled stroke that only moves 5 ms is a small sin." The
**cellist** dissents on the crash: she finds the 5–7 s low tails "right for a jazz club, too long for a pop mix".
The owner has decided that ("Cymbals long for jazz"), so the board records her view and does not ask for a change.

### Ranked improvements (most audible first)

1. **Hi-hat and ride accents from relative velocity, not from fixed thresholds** (hihatinst.cc:72; cymbal.cc:872). Use
   the shoulder only where a stroke stands 15+ velocity over the part's running median, as the hand drums do, and
   let it brighten (a shoulder on a closed hat should stay above ~4 kHz). *Verify:* closed hat 42 at
   v24/48/80/112/127 in a constant-velocity eighth-note file. The 200-ms centroid should stay within ±20 % across
   v80→127, with no 715 Hz peak; a constant v110 ride should keep its bow centroid (~11 kHz).
2. **The stick snare's wires and click, fitted to a recorded stick snare, and the brightness rising with force**
   (research/stick_snare.md: "nothing fitted"). *Verify:* the 4–8 kHz octaves at v112 within ~6 dB of a recorded
   snare's (the brushed snare already reaches −7/−10 dB). The share above 2 kHz in the first 30 ms should rise
   monotonically from v24 to v127 on 38, 40, the toms, the bongos and the timbales.
3. **The 808 cowbell from Program 25 files:** skip the cowbell planner when the kit is analog (midifile.cc:2297,
   `kitOf(pr[9])` is at hand). *Verify:* render analog.mid; the log shows no separate "cowbell" part, and 56's
   spectrum has the machine's two square-wave pitches, not the 2.4 kHz acoustic partials.
4. **Conga slap from key 62 and a deader closed tone:** let a hard 62 on 2 or 4 (or above the median) be a slap, as
   the sequencer convention intends, and press the mute longer and harder. *Verify:* in latin100.mid, the beat-2
   strokes' 30-ms centroid in the slap range the code itself documents (780–1000 Hz, handdrum.cc:638-639), and the
   mute's 451 Hz partial T60 under 0.08 s.
5. **The surdo's muted stroke:** let the hand damp the ring after the mallet's contact, not the attack.
   *Verify:* 86 against 87 at v100, peak within 6 dB, with the 62 Hz T60 still at ~0.4 s.
6. **The ride's sustain and its bell:** lengthen the 22" ride to at least the crashes' low and mid T60. Raise the cup's
   gain until a bell stroke is 3–6 dB over the bow at equal velocity, with a lower, more tonal centroid. *Verify:*
   with dec.py and ana.py on ride.mid, 53 above 51 at v80 and v120, and ride T60 (1–4 kHz) at or above 4.5 s.
7. **Hand-drum ring and tuning by the open tone:** a longer (0,1)/(1,1) ring on the bongos (T60 0.04 s now). Tune
   the conga pair by the (1,1) to a player's interval, and say so in the knob names (PJ_CONGA_HI/LO). *Verify:* pk.py
   on latin.mid, bongo 60 T60 ≥ 0.15 s at its main partial, and conga 63/64 open tones a fourth or fifth apart.
8. **Steady cowbell level across the planner's strokes:** keep mouth/body/crown within ~4 dB at equal velocity
   unless muted. *Verify:* key 56 at v24..127 monotonic in peak level, with no 13.9 dB step between v80 and v127.
9. **The bomb test at fast tempi** (rideplan.cc:909-912): find why `at[i]` misses the beat at 200. *Verify:* the
   jazz200 log reads "feathered with the bass 48 times, 0 bombs".
10. **A brighter Egyptian tek and a cracking sakka** (handdrum.cc:875-905). *Verify:* `-inst darbuka -seq` tek
    centroid in the first 30 ms ≥ 2 kHz (to be checked against a recording first), and sakka at least as bright as
    the tek.
11. **The first open hat of a piece and the pedal's memory:** start the foot where the first 46 wants it. *Verify:*
    hh46.mid peaks monotonic in velocity from the first stroke.
12. **A TR-909 set and the machines' knobs** (decay, tune, tone by CC or NRPN), for techno files. *Verify:* a Program 26
    file (to check against the GS map) logs a machine part, and a CC on the kick changes its measured T60.

The scripts and renders are in
/home/jyrki/claude-tmp/claude-1000/s/770024715096/scratchpad/review/round2/drums/ (`ana.py`, `dec.py`, `pk.py`,
`bright.py`, `swing2.py`, `stat.py`).


## Voices and choirs

**Instruments:** the choir (GM 53, Choir Aahs), Voice Oohs (54), Synth Voice (55), the choir pad (92) and the lead
singer (GM 86 and every part with lyrics in a MusicXML score or MIDI file).

**Guests:** a choral director trained in the Thomanerchor's Lutheran tradition, a vocal pedagogue and voice
scientist, a Gospel choir director born in Atlanta, a Georgian polyphony singer, a Bulgarian women's-choir singer
and an Italian opera coach. The guests are invented, as is the board.

**How we tested:** every figure below comes from dry renders at 48 kHz with the frozen binary (`review/pj`). We
used short MIDI and MusicXML files written for this chapter, plus three real scores:
- Schubert's *Gute Nacht* (Winterreise no. 1; the baritone part alone, `-only voice-lead`, 266 notes);
- the hymn *Abide with me* (SATB);
- Delibes' *O salutaris*.

Our tools:
- **Pitch** was measured two ways: a YIN tracker, and the power-weighted centroid of the strongest harmonic over a
  window. In *Gute Nacht* the YIN tracker was biased by up to -11 c, because on [o] the third harmonic stood 25 dB
  over the fundamental. Wherever the two methods disagree, we report the harmonic method.
- **Formants** come from LPC.
- **"2-4k/0-2k"** is the energy ratio between those two bands.

Scripts and renders are in `review/round2/voices/`.

### What convinces

**The choir tunes its chords like a choir.** We sang C2-G2-E3-C4 and logged the tuning with
`PJ_CHOIR_TUNEDBG=1`:
- the fifth is +1.9 c over the bass (a pure 3/2 is +2.0);
- the major third is -12.4 c under its equal-tempered place (a pure 5/4 is -13.7);
- the octave is off by only -0.3 c.

A held common tone moves little: the soprano's G4 went from +2.3 c to +3.9 c into the next chord of the chorale.
Each chord's mean stays on equal temperament, so a long chorale cannot drift.

The *Kantor* liked this: "Pure thirds that do not slide flat over a verse. That is what we drill."

The timpanist liked the mechanism: the pull is weighted by the weaker partial's level over the squared harmonic
number (MANUAL.md, choir section). That is close to how the ear resolves low partials.

**The singers are individuals, and their vibrato is choral, not operatic.** We set `PJ_CHOIR_N=1` so that one
singer sang:

| singer and note | vibrato rate | half-extent once grown |
|---|---|---|
| soprano, G5 | 4.9 Hz | ±26 c |
| bass, E2 | 5.2 Hz | ±12–14 c |

That matches choir.cc:198-199: an extent of 35 ± 12 c, scaled 0.7 for the basses and 1.2 for the sopranos, and
shaped by the "piano 60 %" growth.

The pedagogue: "Choral singers narrow their vibrato against the soloist's ±50–100 c (to check, Sundberg's
figures). These sit where a good amateur chamber choir sits."

**Dynamics are more than a fader.** A3, one note per velocity, measured over 1.0-2.8 s:

| velocity | level | centroid | 2-4k/0-2k |
|---|---|---|---|
| 25 | -9.9 dB | 547 Hz | -30.5 dB |
| 127 | +10.8 dB | 746 Hz | -20.3 dB |

That is a 20.7 dB span, and the upper band gains 10 dB more than the whole. A4 spans 21.7 dB, with the centroid
rising from 587 to 958 Hz. Across the range the level at velocity 80 is even: -26.6, -26.6, -25.3 and -25.9 dB at A2,
A3, A4 and A5.

In a four-part chorale (G major, eight chords), going from velocity 40 to 100 raises the level 13.6 dB and the
centroid from 629 to 748 Hz. The orchestra chapter's first complaint, "dynamics as a fader", does not apply to the
choir.

**The vowels are where the manual says they are.** LPC on the aahs: F1/F2 of 554/1015 Hz at A2 and 601/1106 Hz at
A3, a dark choral [ɑ]. On the oohs: 311/937 Hz and 338/1000 Hz, an [u] to [ʊ].

**The stage is real.** With the default room:
- a soprano-only key comes out +4.8 dB left;
- a bass key comes out 3.4 dB right;
- below 150 Hz the bass key keeps its mono sum (-0.6 dB, correlation -0.16). This is not the anti-phase problem found
  in the orchestra's GM 49 basses.

Dry renders are mono by design (correlation 1.00). A channel pitch bend of +50 c was followed to +51 c, so a file
can retune a choir.

**The Lied singer is in tune.** In *Gute Nacht* (266 notes of at least 0.55 s, baritone an octave under the written
part):
- across each note's middle, the median deviation from equal temperament is -0.8 c, sd 5.2 c;
- in the first 40-240 ms of each note the median is 0 c, and not one onset is more than 50 c off (241 notes inside
  the line, 25 after a rest);
- the long notes' vibrato is narrow: ±20 c (5-95 % peak to peak, 40 c).

The German concertmaster: "That is a Lied voice, not a stage voice. For Winterreise I would not ask for more."

**Vibrato follows the dynamic, as the owner asked.** On held baritone notes the half-extent is ±17-20 c at pp and
±28-33 c at f, at 5.8 Hz. A soprano vocalise sits at 5.8-5.95 Hz and ±26-28 c at mf.

**The singer's formant is there in the low voice.** On a held baritone [a], the 1/3-octave band at 2.5 kHz stands
-8 dB under the spectrum's peak at A2 and -11 dB at D3. Speech typically sits near -25 dB there (to check). The
pedagogue accepts the cluster's position, but see below for how it holds up as the note rises.

**Words in several languages, mostly right.** The Italian words in a test line (`PJ_LYRICS_TRACE=1`):
- the geminates come out right: *notte* as 'n.[O].t t.[e], *terra* with the double trill, *languisce* with ʃ.ʃ;
- the open vowels are right: *notte* [ɔ], *celeste* [ɛ];
- *città* is stressed on the final syllable, as written.

O salutaris is read in the Roman manner, and the log says why ("its composer ... is not of the German-speaking
lands").

### The guests' objections

**The Thomanerchor director (the topic expert for German choral practice):**
1. **"A choir that sings words does not exist here."**
   - A part with lyrics becomes one lead singer, whatever its program. In *O salutaris* the two parts marked program
     53 (Choir Aahs, `<midi-program>53</midi-program>` in the score) were each sung by one soloist. The log says
     "channel 1: ... sung by a mezzo", "channel 2: ... a contralto", "1 at once, one voice".
   - The 24-singer choir (choir.cc) has vowels only.
   - So a Bach chorale with text becomes a solo quartet, and Faist's Te Deum "for choir and organ" becomes two or four
     soloists.
   - "My boys are forty. You give me four."
2. **"In a hymn the tenors and basses sing the words too."**
   - In *Abide with me* the text is printed between the staves, attached to the upper staff. The log shows the tenor
     and both bass channels beginning "~ ~ ~ ~", which means no syllables.
   - The backing rule (`PJ_SINGER_BACKING_DB` 6) then puts these lines 6 dB down as wordless backing.
   - In a hymnal, the words printed between the staves belong to all four parts.
3. **The choir sings Bach and Gospel the same way.** choir.cc never reads the director's style or era: a grep for
   style, baroque or genre finds nothing. Only the vibrato's depth comes in, as a cue (choir.cc:378-380). The vowel
   is always the dark [ɑ], and the vibrato is always the ±26 c soprano measured above.
   - "For Bach I want the boys' near-straight tone and a forward [a], not this Romantic dark sound."
4. **Entries are soft.** The first chord of the chorale rises 10/50/90 % in 22/110/371 ms at p and 30/103/340 ms
   at f; the oohs take 37/192/447 ms. "In a chorale the whole choir arrives together on the consonant." Since the
   aahs have no consonant, the attack is the breath only.
5. A small point of German diction: *eingezogen* is read as '[a I^].N g.[@]..., that is [ŋ] across the boundary
   between *ein* and *ge*. Stage German keeps [n] there.

**The vocal pedagogue and voice scientist (the "builder" of the voice):**
1. **Long notes start off pitch.** In our vocalise every held "Ah" after a rest began low and took most of a second
   to arrive. Soprano A4, spectral peak at 0.05-0.35 s: 421 Hz, -77 c. YIN gives -108 c at 40 ms, -52 c at 0.4 s and
   -9 c at 0.8 s. The baritone did the same: about -60 c on average over the first 0.5 s, on all three notes, at pp,
   p and f.
   - In the Italian line, "ben" (B♭5 after A5, a 4 s note) began **sharp**: 995 Hz against 932 Hz (+113 c),
     settling after about 0.85 s. The same note on "a" did the same, +99 to +129 c.
   - On "men" it landed at -4 c.
   - So the cause lies in vowel and plosive onsets on long notes. *Gute Nacht*, whose notes last 1.3 s at most,
     shows none of it.
   - "A semitone's scoop on every entry is the first thing a teacher removes."
2. **The singer's formant fades as the baritone rises.** At F3 the 2.5 kHz band falls to -20 dB under the peak, from
   -8 dB at A2. The 2-4k/0-2k ratio goes -12.6, -13.8 and -23.1 dB at A2, D3 and F3. A trained baritone keeps the
   cluster nearly constant across the middle voice (to check).
3. **The oohs and the choir pad are close to sine tones in the treble.**
   - At A4 the oohs' centroid is 446-494 Hz and the pad's 442-452 Hz, with f0 at 440. The pad's centroid does not move
     with velocity at all.
   - Their 2-4 kHz band is -41 to -55 dB under 0-2 kHz at mf.
   - The pad's LPC gives F1/F2 of 247/754 Hz at A2, a hummed [u].
   - "No vowel left to hear. A pad and the oohs that measure the same are one sound under two names."

**The Gospel director from Atlanta (born into the tradition):**
1. **"The Gospel manner switched on because my title said 'hallelujah'."** The log says "sung in the gospel manner
   (the title's 'hallelujah')". It brought 4 scoops and a 40 ms lay-back, and the voice chosen was a contralto.
   - "Recognising Gospel from a word is a guess. A shout chorus has no hallelujah in the title half the time."
2. **"Behind a Gospel lead there is a choir, and here it is the Lutheran one."** A Gospel file's GM 53 part gets the
   same dark [ɑ] (F1/F2 554/1015 Hz) in the church acoustic. "Our choir sings forward, open [a], chest voice up to
   about C5 for the women (to check), with the backbeat in the consonants."
   - The response-choir logic in src/sing_soul.h:12-13 (straight tone, on the beat, the backbeat accented) applies
     only to worded lead-singer parts, never to GM 53.
3. **Synth Voice (55) changes its vowel with how hard you hit the key.** At E5 the centroid jumps from 974 Hz at
   velocity 50 to 2131 Hz at velocity 80, and the 2-4k/0-2k ratio from -14.1 to +2.3 dB, a 16 dB step. At A3 the
   centroid goes 659 Hz at velocity 50 and 420 Hz at velocity 80, so it does not even rise with velocity.
   - The code says why: "the vowel from the key's speed" (lead.cc:294-297, scatFormants lead.cc:1378).
   - The level curve is uneven too: velocity 25 is 16-19 dB under velocity 80, while velocity 50 is only 2-12 dB
     under.
   - "On a church keyboard the synth voice holds an 'aah' pad. A player who leans on one chord should not get a
     different syllable."

**The Georgian polyphony singer:**
1. **Georgian is catalogued but not built.** SingingStyles.md lists Georgian chant (42) and Georgian folk polyphony
   (169), with "non-tempered tuning" and krimanchuli. In src/ the only trace is a comment (sing_registers.h:17).
2. **The choir's ear pulls toward just intervals.** That is our system: a third -12.4 c, a fifth +1.9 c. It is not
   Georgian, whose steps sit between the tempered ones (to check: the published Gurian and Svan scale studies vary).
   - In our test with a drone, parallel fifths and fourths, and a cluster, every interval landed within ±1.3 c of
     tempered or just.
   - A file can bend whole channels (we measured +51 c for +50 c), but only part by part, and only if the parts sit on
     separate channels.

**The Bulgarian women's-choir singer:**
1. **The seconds come out polite.** We sang D4 and E4 at velocity 110. The interval came out 201 c, a smooth whole
   tone, and on the same dark [ɑ]. "We sing them hard and bright, so that they ring and beat. Our sound lives in
   2-4 kHz." Here, at A4 velocity 110 the 2-4k band is still 20.7 dB under 0-2k.
2. **There is no ornament language.** The short glottal ornaments, the cut-offs and the *izvikvane* shout exist only
   as entries in the catalogue (SingingStyles.md:1158).

**The Italian opera coach:**
1. **Stress errors in the reader.** From the trace:
   - *crédimi* is stressed on "di" (k.r*.[e] 'd.[i] m.[i]);
   - poetic *almén* is stressed on "al";
   - *perché*, with its written accent, gets no stress mark at all. *città* is right, so the accent is read on à but
     not on é.
   - "Caro mio ben is the first aria every student sings. Its second line has the wrong stress twice."
2. **Every single r is trilled.** *caro*, *amore* and *credimi* all show r* (a trill). In Italian diction a single r
   between vowels is one tap, and only *rr* rolls (*terra*). The Spanish reader already makes this distinction
   (lyrics_iberian.h:6, "r one tap").
3. **The style comes from a composer lookup, and our override was ignored.**
   - Giordani (c. 1751-1798, to check) was rendered as "romantic" ("the score's era: romantic, by its composer"),
     because he is not on the list.
   - `PJ_SINGER_STYLE=baroque` gave a byte-identical file (same md5). The variable is read only when the style is
     otherwise undecided (jazzsinger.cc:2793-2795).
4. **The vibrato is too narrow for opera.** ±26-28 c at mf is right for Schubert and narrow for Verdi or Puccini.
   There is no operatic school, with a wider vibrato and more of the singer's formant, for a *Tosca* score to reach.

### The board

- **The concertmaster** accepts the Lied singer as the best thing in this chapter: intonation sd 5 c and clean
  onsets on real repertoire. He sides with the *Kantor* that the missing choir with words matters more than any
  timbre.
- **The oboist** sides with the Italian coach on the scoops. "We fixed reed attacks that start flat and snap in. This
  is the same fault, a semitone wide." She would test with the onset window the orchestra chapter used.
- **The timpanist** points out the measurement trap. Our first tracker put *Gute Nacht* 11 c flat, and that turned
  out to be a weak fundamental on [o]. Any automated check of the singer must use harmonic tracking.
- **The Hungarian bassist** disagrees with the Thomaner: "Village choirs sing with vibrato and dark vowels. Do not
  straighten everyone." He wants the style choice on the choir, not a new default.
- **The Seoul cellist** finds the choir pad and Voice Oohs indistinguishable in measurement (centroid at f0 at A4)
  and asks for one of them to move. On Synth Voice she backs the Gospel director: pop producers expect a sustained
  vocoder-like "aah". A per-key scat syllable is a different instrument.

### What to fix first (most audible first)

1. **A choir that sings words.**
   - Fix: a part with lyrics whose program is 53/54, or whose name says choir, chorus, SATB or Chor, should be sung by
     a section of N singers of that part, with the choir's per-singer scatter, sharing the words and cut-offs.
   - Verify: the *O salutaris* log names a section rather than "one voice". A render of one worded part shows the
     choir's 4-7 c spread of mean pitches between singers and an onset spread of about 80 ms, measured as on the GM 53
     choir.
2. **Hymn words belong to all four parts.**
   - Fix: when lower staves have no lyrics but share the upper staff's rhythm, lend them its syllables.
   - Verify: for *Abide with me*, channels 2, 4 and 5 log "begins: A-BIDE ...". The 6 dB backing cut no longer
     applies, and the tenor sits within 3 dB of the alto.
3. **Long notes should land on pitch.**
   - Fix: remove the vowel- and *b*-onset scoop and overshoot on held notes (-77 c and +113 c, settling in 0.8 s).
   - Verify: the spectral peak over the first 0.05-0.35 s of a 4 s "Ah", "a" or "ben" lies within ±20 c of the
     target, as "men" already does (-4 c).
4. **Italian reading.**
   - Fix: honour a written é or ó as stress, add proparoxytone stress for clitic forms (*credimi*, *dimmi*) and stress
     on truncated forms (*almen*, *amor*), and make a single r one tap.
   - Verify: with `PJ_LYRICS_TRACE`, *perché* shows 'k, *credimi* 'k.r, *almen* 'm, and *caro* shows r without *.
5. **The choir follows the director's style.**
   - Fix for Baroque and Lutheran: vibrato ×0.4-0.5 and a brighter [a].
   - Fix for Gospel: an open [a], chest voice, firmer and quicker entries.
   - Fix for Bulgarian: the chest open-throat sound, with the second left rough instead of pulled just.
   - Verify: one singer's half-extent (`PJ_CHOIR_N=1`) at or under 13 c in a Baroque file. In a Gospel file, 2-4k/0-2k
     at A4 f at least 6 dB above today's -20.7 dB, and 10-90 % onset under 150 ms.
6. **Synth Voice keeps one vowel per phrase.**
   - Fix: hold the vowel for a phrase, or take it from the knob, instead of re-rolling it per key speed.
   - Verify: centroid and 2-4k/0-2k rise monotonically from velocity 25 to 127 at each of A2-E5, with no step over 6 dB.
     Level at velocity 25 and 50 differs by more than 4 dB at every key.
7. **Separate the choir pad from Voice Oohs.**
   - Fix: give the pad a vowel the ear can name (K2's default nearer [ɔ] to [ɑ]) or more upper partials.
   - Verify: at A4, the pad's centroid at least 1.3× f0, and 2-4k/0-2k within 15 dB of the oohs' at the same velocity
     but clearly different in F2.
8. **Keep the singer's formant up the baritone's range.**
   - Verify: the 2.5 kHz band within 6 dB of its A2 level (-8 dB re peak) on held [a] at D3, F3 and A3.
9. **Non-tempered traditions.**
   - Fix: a choir tuning by style (Georgian: JI pull off, a scale table; `PJ_CHOIR_JI=0` exists as the switch) and
     krimanchuli through src/sing_registers.h.
   - Verify: `PJ_CHOIR_TUNEDBG` shows the table's steps and not 5/4 pulls.
10. **Small items.**
    - Let `PJ_SINGER_STYLE` override a score's era, or say in the log that it was ignored.
    - Add Giordani, Caccini and the other *arie antiche* composers to the era list.
    - Keep [n] before *ge-* in German compounds (*eingezogen*).
    - Verify: the log and the trace.


## Electric and electronic instruments

*Panel: the Konzertmeisterin (German school), the oboist (Paris/Vienna, period practice), the timpanist-acoustician,
the Hungarian double bassist, the Seoul-born cellist. Guests: a Rhodes and Wurlitzer technician (tines, reeds,
pickups), a Hammond and Leslie technician, an analog synth designer (transistor ladders, the classic mono and
polyphonic circuits), a Chicago house producer, a Berlin-school sequencer musician, and a Memphis soul organist.
Orchestra hit (GM 56) is covered only briefly.*

**How we worked.** We used the frozen binary (`review/pj`) at 48 kHz with `-room dry` and `-director off` unless
stated otherwise, and set `PJ_PLAY_VELMEDIAN=127` so that velocity reaches the instruments. We wrote small MIDI
files with Python:
- velocity ladders (v20/40/64/90/110/127) on C2-C6 for the electric pianos, and on E1-C3 for the synth basses;
- held chords for every pad, FX, synth-strings and synth-brass program;
- a dry tonewheel run of C4-B4 on the 8' alone;
- one held note through the Rotary, slow and fast;
- the percussion through legato and detached notes;
- a 16th-note sequencer line at 125 a minute, with and without a CC 74 sweep;
- a four-bar soul vamp on GM 17 played the default way.

The organ's override knobs (`PJ_TONEWHEEL_UPPER/PERC/VIB/ROTARY`) set the registrations. The scripts and renders are
in `review/round2/electric/` (`tools/mk.py`, `an.py`, `velan.py`, `seqan.py`). Anything recalled from memory and not
checked here is marked *(to check)*.

### What is modelled

- **GM 5, the tine piano** (`src/tinepiano.cc`, 866 lines). Each key is a cantilever tine with two polarisations, a
  tonebar, a Hunt-Crossley neoprene hammer, a felt damper, and a pickup flux law with its EMF. The harp's coil
  groups feed one of five outputs: the Suitcase preamp, the whole Suitcase, a Stage DI, a valve combo, or two
  Leslies.
- **GM 6, the FM piano** (`src/fmsynth.cc`). The factory E.PIANO 1 voice byte for byte, on reverse-engineered
  envelope arithmetic, played as a two- or three-generator unison.
- **GM 17-19, the tonewheel organ** (`src/tonewheel.cc`, `tonewheelplan.cc`, `rotary.cc`, about 3100 lines). It has
  91 wheels on 12 gear ratios, wheel flaws, leakage, nine contacts per key, the single-trigger percussion, the
  scanner, the preamp, and up to four Rotary cabinets in the room. A planner chooses manuals, drawbars, Rotary speed
  and the ending.
- **The synths** (`src/lead.cc`, 2564 lines). One analog core is used throughout: an expo converter, an integrator
  ramp, a Schmitt reset, a 2x-oversampled Huovilainen ladder and an OTA. On top of it sit per-patch circuits:
  - PWM, sub-octave flip-flops, a second core with sync, a ring modulator and a folder;
  - formants, a BBD chorus, an ensemble and a phaser;
  - clocked staircase oscillators for the DCO patches;
  - for some pads, physical sources instead: a glass plate, metal pipes, and puhuja singers for the choir pad.
- **Missing:** the reed electric piano. The 200/200A is researched (`research/electric_pianos.md` §4, line 283)
  but not built, and `-inst nosuch` lists no Wurlitzer-type instrument.

### What is convincing

**The tine piano's bark grows from the bass up, as it should.** On the Stage DI (table below), C2 goes from
second/third harmonics at -27/-51 dB under the fundamental at v20 to +1.5/+5.7 dB over it at v127. C3 reaches
+10/+9 dB. C4 stays at -12/-10 dB and C6 under -33 dB. This is the pickup's bell-shaped flux law folding the tine's
swing (tinepiano.h:21-24): soft notes come out nearly sine and hard bass notes bark. The level span is 22-29 dB from
v20 to v127 (peak), and the centroid triples in C3 (125 -> 647 Hz). The Rhodes technician called this the best
single proof that the pickup geometry, not a filter, makes the tone. The factory stretch shows: C2 -5.5 c, C3 -3.3,
C4 -1.1, C5 -0.1, C6 +1.1 c. Decay rates are 1-1.5 dB/s at C2, 4 dB/s at C3, 6-7 at C4/C5 and 13 at C6.

| Stage DI | v20 rms | v127 rms | span | centroid v20 -> v127 | h2 / h3 at v127 |
|---|---|---|---|---|---|
| C2 | -47.5 | -25.3 | 22.2 dB | 68 -> 303 Hz | +1.5 / +5.7 dB |
| C3 | -52.9 | -21.1 | 31.8 dB | 125 -> 647 Hz | +10.4 / +9.4 dB |
| C4 | -48.1 | -20.0 | 28.1 dB | 246 -> 531 Hz | -11.9 / -10.2 dB |
| C6 | -46.0 | -17.3 | 28.7 dB | 984 -> 1188 Hz | -47 / -34 dB |

**The FM piano is the 1983 voice, honestly.** We decoded the voice bytes in fmsynth.cc. The carriers' key-velocity
sensitivities are 2, 2 and 0 (ops 1, 3, 5). The modulators have 7 (op 2, ratio 14, the "tine"), 6 (op 4) and 6
(op 6). So velocity should move timbre and hardly move level, and that is what we measured:
- at C4, rms rises only 2.3 dB from v20 to v127, while the centroid goes 271 -> 1086 Hz;
- at C6 the centroid goes 1078 -> 3472 Hz.

The Seoul-born cellist, who has used that voice on a hundred sessions, said this flat level with a brightening bite
is exactly why producers rode the fader. The three-generator unison gives ±3-6 dB slow beating in the decay (C4 v90:
-31, -35, -31, -38, -41 dB at 0.2 s steps), which a single generator never has. It is a choice, documented at
fmsynth.cc:285-300.

**The tonewheel generator is built from its gears.** The ratios at tonewheel.cc:23 predict C -0.58 c, C# -0.68,
F -0.68, G# -0.71, A exactly 0.00 and B -0.59 (two-to-the-n teeth). Measured on the 8' alone, C4-B4 fall within
0.6 c of that prediction and within ±0.9 c of equal temperament (C4 -0.66, C#4 -0.87, A4 +0.43, F#4 +0.62). The
residual up to +0.6 c from F upward is within our method's error. The Hammond technician was pleased that the
famous near-equal temperament comes from the gear table itself, not from an offset list. The scanner runs at exactly
6.87 Hz. V1 measured ±7.0 c and V3 ±19.1 c at A4, in line with the ±8/±20 c the notes cite (tonewheel.cc:894-896).
C3 gives ±9.9 c with 9 dB of amplitude ripple, the chorus' mixing of dry and scanned signal.

**The key click follows key speed.** Over 4 kHz the onset peak rises from -40 dB (v20) to -21 dB (v127). That is
19 dB more click, 23-40 dB above the steady treble, and the rise to within 6 dB of the peak takes 1-4 ms at v20 and 0.2-0.7 ms at v127.
The Hammond is not velocity-sensitive in level. But contacts closing over 3 ms (soft) or 0.1 ms (hard) is the real
mechanism (tonewheel.h:18-20), and the technician accepted it.

**Single-trigger percussion works.** With the 3rd at fast decay, a held C4 pings at -12.6 dB. The overlapping notes
D4 -> E4 -> F4 do not re-strike: E4's third harmonic stays at -44 dB against a fresh -16 dB. The percussion stays
dry of the scanner (tonewheel.cc:882). The decay ends early by the valve law (tonewheel.cc:863-877). Fast reaches
-3 dB at 60 ms and is gone (-30 dB) by 173 ms. Slow reaches -3 dB at 267 ms and is gone by 764 ms. Soft is 8.5 dB
under normal.

**The synth core holds pitch and answers the filter.** Across C3-C5 and v20-v127, lead-saw stays within ±0.6 c and
the synth basses within ±1.6 c, the autotune at work. With a CC 74 sweep the synth bass's 16th-note line opens from
a 183 Hz to a 909 Hz centroid (×5) at a steady level (sd 1.5 dB). On a sequencer line synth-bass-1's onsets move by
only -1.0 ± 0.6 ms between director on and off, which the Berlin sequencer musician called "a machine, as it should
be". The CC 71-74 sound controllers reach the synths (midifile.cc:10692). When the file does not turn them, a knob
rider does (midifile.cc:8742-8746).

**The pads are differentiated circuits, not one preset with knob changes.** At the 50-ms window:
- choir-pad (three singers per key) takes 0.91 s to come within 3 dB of full;
- pad-warm, pad-polysynth and pad-halo speak within 10-50 ms, as GM pads do;
- the chorused pads are wide: L/R correlation 0.55-0.67, side 5-7 dB under mid;
- the string machines are less wide (0.88) and the bowed and sweep pads are narrower (0.87-0.88).

**Orchestra hit.** It is an orchestra scored per key, not one transposed sample (orchhit.cc:1-26). It drops about
6 dB from the attack to the held body within 0.2 s (-24.2 dB at 50 ms, -30.5 dB from 1 s on), which is a played
sforzando.

### Objections

**The Rhodes and Wurlitzer technician.**
1. **The Suitcase's stereo vibrato is a ripple, not a pan.** At the default intensity (PJ_TINEPIANO_VIB 0.5,
   tinepiano.cc:848), a held C major chord swings only 3.3 dB between left and right at 4.58 Hz. The mod wheel
   turned fully up gives 6.4 dB. At full intensity the swing collapses with speed: 14.7 dB at 2 Hz, 6.4 dB at
   4.5 Hz, 4.0 dB at 6.6 Hz. The cause is in the code. Each CdS cell lets go with a 200 ms time constant
   (tinepiano.cc:765), about as long as one vibrato period at 4.5 Hz. So neither channel ever recovers, and both
   stay shunted. On the instruments the technician services, full intensity throws the sound from one side to the
   other at every speed the knob reaches *(to check: published LDR release ~10-50 ms for the cells used, and the
   depth on a working Suitcase)*. The header promises "its vibrato wide and clean" (tinepiano.h:37). The measured
   swing is not wide.
2. **No reed piano.** The 200A's sound is a different instrument: a struck steel reed with lead-solder tuning, an
   electrostatic pickup, an odd-heavy bark and a tremolo. It is half the soul and pop electric piano repertoire. The
   research is done (`research/electric_pianos.md` §4) and nothing is built. Files written for a reed piano on GM 5
   get a tine.
3. **The top octave is sine-pure.** At C6 the fundamental dominates by 33-47 dB at every velocity. In the first
   30 ms the strongest inharmonic partial between 4.5 and 12 × f0 sits 70 dB down. The tine's "bell" (its 5.8-9 ×
   modes, tinepiano.h:6-7) should be the main thing heard up there in the attack *(to check against a measured
   upper-register strike)*. The mid register shows it at -25 dB (C4) and -29 dB (C5) within 30 ms.

**The Hammond and Leslie technician.**
1. **Four Leslies by default, and the main one too fast.** The organ plays through four Rotary cabinets
   (`PJ_ROTARY_COUNT` 4, tonewheel.cc:376). Their speeds were chosen to stay away from simple ratios, so together
   they chorus. The upper manual goes 75 % to cabinet 0, which runs at ×1.172 (tonewheel.cc:378) with the model's
   own drum ratio of 1.6 (c == 0 gets no published ratios, tonewheel.cc:395). Measured on a dry held C5:
   - fast: horn 7.8 Hz, drum 4.9 Hz;
   - slow: horn 0.92 Hz, drum 0.60 Hz.

   The project's own research gives a measured 122 at horn 6.67/0.80 Hz and drum 5.70/0.67 Hz, with other units at
   396-409 rpm (research/rotary.md:27-28, 131-132). So the drum is 14 % slow on fast and the horn 17 % fast. Their
   ratio of 1.6 is not the 1.17-1.20 of a real cabinet. The comment at tonewheel.cc:369-373 assigns "x 1.081, the
   model's own horn/drum" to cabinet 1, but the array gives cabinet 0 the ×1.172 and the 1.6 ratio. Comment and code
   disagree. The technician's verdict: most records the panel's guests grew up on were made with one 122 and two
   microphones, the top and the bottom *(to check)*. Four cabinets is a choice for a room-filling sound and could be
   offered as an option, but it should not be the default for GM 17.
2. **A dry organ is not quiet.** In a held A4 with the Rotary and the vibrato off, the planner's ending gesture
   pulls two drawbars and opens the swell: 008000000 -> 008808000, the level up 12 dB and h4 from -42 to +3 dB.
   It does this even when the drawbars were set by hand with `PJ_TONEWHEEL_UPPER`. The ending is idiomatic. But a
   registration set by hand should be the registration heard, or the log should say clearly that the planner will
   move it.

**The Memphis soul organist.**
1. **The walking bass is split between pedals and lower manual.** In our four-bar vamp the root-fifth bass (C2-D3)
   ended up with 9 notes on the pedals and 7 on the lower manual. The rule takes a low note to the pedals only "a
   fifth or more, below C3" (tonewheelplan.h:8-9). So C3 and D3 move to the hands, and the bass changes colour
   inside the line. An organist plays the whole line on one division: pedals, or the left hand with the pedals
   doubling.
2. **The piece is read as Classical.** The director printed "Classical, hairpins to each phrase's climax" for a
   gospel-soul vamp. The organ planner meanwhile called it "jazz" and registered 438000000 with C3 and the Rotary
   fast in one phrase. The organ's choices are good. The director's dynamics are those of a string quartet: the
   per-beat levels swing 5 dB inside the second bar (-21.5 vs -26.4 dB). The organist asked for a soul/gospel
   reading, with the swell pedal as the dynamic, the Rotary rides, and no hairpins.

**The analog synth designer.**
1. **Velocity is level, as GM expects, but the instruments were not built that way.** Synth bass 1 spans 26-27 dB
   in rms from v20 to v127 (C2: -42.9 -> -16.1 dB). Lead-saw spans 21-24 dB and synth-brass 1 about 19 dB. Many
   of the circuits modelled had no velocity at all, or an accent that opened the filter and VCA by a fixed step
   *(to check per instrument)*. The project's own corpus study says 35-39 % of synth-bass parts have one velocity
   and the median is 100 (research/synth_bass.md §1). So a 27 dB ladder means that the few files that do vary
   velocity will jump in level far more than a synth player would. The designer would move more of the velocity
   into the filter (velCut) and keep about 10-12 dB for level.
2. **Lead-square has strong even harmonics.** h2 is -8 to -24 dB at C3-C5, because the patch's PWM depth 0.15
   (lead.cc:214) moves the width off 50 %. A "square" lead is defined by its missing evens. The designer would
   centre the PWM on 50 % with a smaller depth, or call the patch a pulse.

**The Chicago house producer.**
1. **No accent-and-slide bass.** The 1980s acid bass line runs on a diode ladder: an accent that raises the filter
   envelope and VCA together, and a slide that glides only between tied notes. Neither is built: no 303-type patch,
   no accent law (grep finds none in src/). Synth bass 2 has a 25 ms glide on slurs (lead.cc:271). House files on
   GM 39/40 are played with a clean round bass, which is fine for deep house but not for acid.
2. **The tight timing is right.** Bass onsets held to ±0.6 ms of the grid. This is what a drum machine and a
   sequencer give, and the producer wanted it kept.

**The Berlin-school sequencer musician.**
1. **The sequencer line was read as a Baroque piece.** For a 64-step pattern the director printed "Baroque,
   terraced dynamics … 2 echoes (softer, towards the fingerboard) … articulation: detached, leaps and before strong
   beats more". It also printed "19 beats, 100 a minute (from 125 to 125)", although the line was at 125. A step
   sequencer at a fixed gate has no echoes and no fingerboard. On synth-bass-1 the effect was small (level sd
   1.0 -> 1.1 dB, timing unchanged). On lead-saw the envelope-aligned onsets moved -0.6 ± 7.8 ms against director
   off, with a few steps 25 ms out *(our alignment is ambiguous by a period at 130 Hz; to check with a click-like
   patch)*. The musician asked that a sequencer-like part (100 % on grid, flat velocity, ≥ 16 steps of one note
   length, a synth program) be recognised and left mechanical. The movement should come from the filter knob,
   which the knob rider already turns.

**The board.** The timpanist-acoustician would make the Suitcase cell and the four Rotaries the first two fixes:
both are measurable, both sit in a few lines of code, and both change the sound of every file that uses GM 5 or 17.
The cellist warned against "fixing" the FM piano's flat level; it is the original's. The Hungarian bassist liked
the tine piano's bass bark and wanted the same care given to the reed piano. The oboist noticed that the organ's ending swell is a gesture
she would expect from a player, not from a stop list, and asked only that it be logged. The Konzertmeisterin's
objection was general: the director's classical readings (hairpins, terraced echoes) should not reach the electric
and electronic parts unless the style says so.

### Ranked improvements (most audible first)

1. **Suitcase vibrato depth.** Shorten the CdS release to a measured value (tens of ms) or let it scale with the
   rate, so that full intensity pans fully at 4-6 Hz. Check: `ep1_hold.mid`, preamp output, mod wheel 127. The L-R
   swing at 4.5 and 6.6 Hz should be within 3 dB of the 2 Hz figure, which is 14.7 dB now (`tools`: the swing
   script in this chapter).
2. **One Rotary at published speeds as the GM 17-19 default.** Make `PJ_ROTARY_COUNT` 1 the default, or make the
   main cabinet the published one: horn 6.67/0.80 Hz, drum 5.70/0.67 Hz, ratio 1.17-1.20. Keep four cabinets as an
   option, and fix the comment at tonewheel.cc:369-373. Check: `org_one.mid` 8', Rotary fast/slow; the AM and FM
   rates of the horn (>1.5 kHz band) and of the drum (250-700 Hz).
3. **Build the reed electric piano** from `research/electric_pianos.md` §4. Choose it for GM 5 by style, or by name
   with `-inst electric-piano-reed`. Check: the odd/even harmonic ratio against velocity on C3 (the reed's
   asymmetric bark), and the 200A tremolo rate of 5.5-6 Hz (§4, line 313).
4. **A style reading for electric and electronic parts.** Detect step-sequencer parts and soul/gospel organ parts,
   and turn off the classical hairpins and terraced echoes there. Check: the director's log line for `seq_sb1.mid`
   and `soul.mid`, and the per-beat level sd of a flat-velocity sequence (< 0.5 dB on a static patch).
5. **Keep a bass line on one organ division.** Let the planner take a whole low line, by its range and continuity,
   to the pedals (or the lower manual), not note by note at C3. Check: `soul.mid` should log "16 pedals" or
   "16 lower", not 9/7.
6. **Accent and slide for a synth bass** (a 303-style patch, or an accent law on synth-bass-2): accent opens the
   filter envelope and VCA by a step from velocity ≥ ~100, and the glide comes only on overlap. Check: centroid and
   level of accented against plain steps in a 16-step line, and pitch glide time on tied notes.
7. **Synth velocity balance.** Move part of the level span into the cutoff (velCut), keeping about 10-12 dB of
   level from v20 to v127 for GM 39/40/81/82. Check: `sb1_vel.mid`, `saw_vel.mid` rms and centroid columns.
8. **Tine bell partial in the top octave.** Check whether the 5.8-9 × modes reach the pickup at C6-C7 (strike
   point, pickup offset). Check: the strongest inharmonic peak in the first 30 ms of C6 v110 should be within about
   20-30 dB of the fundamental, against a measured upper-register strike *(to check)*.
9. **Honour hand-set drawbars at the ending,** or log the change prominently. Check: with `PJ_TONEWHEEL_UPPER`
   set, h2/h4 of the last held note should stay at their start values.
10. **Lead-square evens.** Centre the PWM so that h2 stays under -25 dB at C4. Check: `sq_vel.mid` h2 column.

### Summary

The tine piano's pickup-driven bark and the FM piano's faithful velocity law are the strongest work here. The
tonewheel generator's gears, scanner, click and single-trigger percussion are close to the service manual. The
synth core holds tune to ±1 c and follows the filter controllers. The two most audible faults are small pieces of
code: the Suitcase's slow CdS release flattens its stereo vibrato, and GM 17 plays four Leslies with the main horn
17 % fast and the drum 14 % slow. The reed piano is the largest missing instrument. The director's classical
reading still reaches sequencer and soul organ parts.

