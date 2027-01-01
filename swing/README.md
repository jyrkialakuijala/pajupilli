# Pajupilli swing

A dance band's sound of the 1930s and 1940s to take apart, in one web page: five reeds, three trumpets and three trombones over bass, guitar, hi-hat and bass drum, and in front of
them a whistler, a barbershop quartet and a mezzo-soprano; all of them physical models, in a ballroom or on a shellac record. A song has an energy
(ballad to fast), a humour (serious to joking) and a place in everyday life, whose sounds open it and come back in it. The
arranger and the other bands are to come.

## Dependencies: only from here to pajupilli

As in `../beatbox` and `../ambient`: files here may include and compile `../src`; nothing outside this directory may need anything in it, and
what is needed otherwise than pajupilli has it is made here (`registry.cc`, `portability.h`). After a change in `../src`, build and check it here.

## Files

- `reeds.h`: the arranger's rules: a melody note and a chord become five notes (unison, close, drop-2, Miller). `reeds_test.cc` checks the chorus.
- `tune.h`: the chorus, 32 bars A A B A, written for this page.
- `phrasing.h`: every note's weight, how it gets lighter, how much of its length it sounds; and the line planned from its end to its beginning
  (`plannedOf`): a phrase is one arch, and a note before a heavier one stays up, grows into it and is held till it is there. The song's own plan is
  `songAt` in `brass.h`: everyone follows it. Who accompanies gives way where the tune moves and comes forward where it rests (`roomIn`), and the
  rhythm section is softer behind one voice (`kForVoice` in `engine.cc`). `moves.h`: the section's bells swinging in time, its
  standing up and sitting down (the trombones' figures wait there for the brass).
- `solo.h`: the clarinet's own sixteen bars in place of the first two A's, every second time the reeds have a chorus: improvised as they come, planned from the
  breaths to the rhythm to the notes. `solo_test.cc` holds a thousand of them against the rules; `render OUT.wav 36 front=0 bar=32` plays one, `seed=` another.
- `vary.h`: the tune as the whistler and the mezzo say it when it comes back: late, early, a note said twice, or a turn on a long one, and the same again
  where the figure returns. The quartet's notes stay as arranged. `vary_test.cc` holds ten thousand choruses against the rules.
- `barbershop.h`: four men's notes, in pure tuning. `voices.h`: the whistler (a mouth's resonance driven by its jet) and the singers (`../src/singer.h`'s
  tract and folds, with syllables, lungs and vibrato of their own here).
- `snap.h`: the singers' finger snaps, off as the page starts: the finger thrown at the palm, and the hollow it shuts. `snap_test.cc` checks each hand. Who snaps when is
  `snapping` in `engine.cc`: with the hi-hat on two and four, all within a few thousandths of a second, a little behind it in a slow song and before it in a fast one;
  everyone but the soloist, or all, or one of them; nobody in the bar before the last A, nor at the song's end. The hands sway 0.25 m, left on two and right on four,
  or, more often the faster the song, stay in place, for eight bars at a time. The singers stand a metre apart.
- `shout.h`: the band's shouts ("Hey!", "Oh, yeah!", "Take it away!"), off as the page starts: `../src/singer.h`'s tract and folds driven as a speaker's, with consonants. In the last bar
  of the first A and of the last everybody hits the first beat and stops, the line is alone, and the rhythm and the snaps are back on three and four (`shoutsIn`, `shout` in `engine.cc`).
  The five singers lean in to the microphone; the rhythm section and the trombonists shout from where they are. Judged with Whisper: the words are understood
  near the band, and in the middle of the room mostly. `shout_test.cc` checks every line and voice.
- `sayings.h`: what is shouted: sayings of someone who loves artificial intelligence ("Attention's all you need!", "We need more compute!"), as sounds and rhythm. The rhythm and the
  pronunciation of the least clear ones were chosen by how sure Whisper is of the words, eight voices in noise; in the full band some are still hard to follow. `crier.h`: one shouter saying one of them, by pajupilli's copy of puhuja (`../src/puhuja`), every vowel on its beat. That takes too long
  to do while the band plays, so the page has a fourth worker for it (`cry.cc`, `build/crier.wasm`): the band asks for its next two lines a chorus ahead (`sw_ask`) and is
  handed them (`sw_cry`, `sw_cried`), all its parts at the same moment. None comes again before the others that fit the tempo. Not ready in time, the band has `shout.h`'s short words.
  `crier_test.cc` checks every saying's beats.
- `bassfigures.h`: what the bass has in an opening instead of walking: each place's one-bar figure, its one release bar, and whether the bass then walks, rests or stays.
- `dances.h`: swing, tango, samba, rumba, paso doble, cha-cha-cha: each a speed and two bars of bass, guitar, hand percussion and steps. Any place goes with any dance.
- `song.h`: energy and humour, and what they make of the band's manner (tempo, swing, bounce, vibrato ..). `scenes.h`: the places (27: train, station,
  office, cars, weather, animals, dance floor, chaos .. ; `render.cc` lists their numbers), as an opening, returns between choruses and glimpses in the tune's holes; the engine knows only `Passage`s. A new
  place is one case in each of four functions there. `scenes_test.cc` holds every one of them against the rules.
- `brass.h`: what the brass says to the reeds' tune (nothing in the first A, soft answers in the second, held trombones in the bridge, everyone in the last; three arrangements, by the chorus: `chartOf`;
  the trombones alone, softly, behind a whistler or singers, in the last A with a background of their own), and the drummer who hears it: set-ups, accents, fills, eights that grow, and who of bass and drums is ahead.
  `brass_test.cc` holds it against its rules. The page starts with both at 60 %, by ear: all of it was "a bit overwhelming" (2026-12-30).
- `endings.h`: how a song ends, 20 ways, calmer than the openings: short, softer and softer, home to the tune's first chord, one sound of the place far away, and
  silence. In one of them a trumpet has the last word, made up anew every time. "End the song" on the page (`sw_end`) puts one in place of the bar after an A part's last long note; which one suits, the song's energy and place decide.
- `traps.h`: the drummer's table: more than seventy small physical models, struck, blown, turned, rushing, of birds, beasts, talk and rain, and the
  dances' hand percussion.
- `Intros.md`: how the bands of the time began their pieces, and the plan the openings came from.
- `COMPRESSION.md`: the drums' and the brass's compressors (`Punch`, `Evener` in `engine.cc`), and how they were chosen.
- `engine.cc`: the band, the room, the record. Three copies run in the page, for the reeds and voices, the rhythm section, and the brass, each on its own core.
- `reednotes.cc`: writes `reednotes_data.h`, the reeds', the trumpet's and the trombone's calibrations from pajupilli's stored ones (it takes a minute an instrument to find them). To
  be written anew when a saxophone, the clarinet or the trumpet is calibrated anew.
- `page.html`, `pack.py`: the page. `./build.sh` (Emscripten; `JOBS=n`) makes `build/engine.wasm` and packs both into `index.html`, one file that runs from a disk.
- `./build.sh native`: `build/render OUT.wav SECONDS [name=value ...] [at=T name=value ...]`, for listening files (`render.cc`).
- `node check.mjs [halves] [fronts] [settings] [scenes] [dances] [endings] [0/3]`: every voicing and setting, the three parts against the whole, the processor time. `node browser.mjs FOLDER`: the page in Chrome.
- `g++ -O1 -std=c++17 scenes_test.cc -o build/scenes_test && build/scenes_test`. `python3 traps_heard.py build/render FOLDER [SCENE [ENERGY HUMOUR]]`: is each
  of the traps heard over the band?
- `python3 notes.py build/render FOLDER`: every reed's notes and tuning against what was written (needs `build/reeds_test`). `voicenotes.py` the same for
  the whistler and the singers.

## What it simplifies

- The guitar is pajupilli's jazz guitar through its amplifier; a 1940 rhythm guitar was an unamplified archtop.
- The bass drum's strokes are seven recordings of the model, made when the page starts.
- The singers have syllables (doo, bah, wah, ooh), no words but the shouted ones, which have no m or n: the model has no nose. The whistler and singers stand still; only the reeds move, and the hands that snap.
- The brass plays open: cup mutes, plungers, falls and shakes are to come, and it rests in the openings, returns and endings (but for the one trumpet) and in the
  other dances. In a ballad only the bridge's trombones play.
- The clarinet's vibrato is the mod wheel's.
- In Miller's voicing the clarinettist, the first alto's player, changes instruments in no time where a riff goes over into a call.
- A dance changes the rhythm section, the speed and the notes' lengths, not the chords: a real tango or paso doble would be in minor.
- Each trap has one voice: a second howl of the same wolf ends the first (so there are two wolves).
- Nothing in the sounds is a copy of a product's or a station's own signal; the chimes and beeps are the tune's notes.
- The song goes round until it is told to end. A new energy, humour or place is heard at once in the manner, in the music at the next return.
