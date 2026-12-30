# Pajupilli swing: review by 25 swing enthusiasts, 2026-12-30

Findings only: nothing was changed. The reviewers are viewpoints given to a language model, which read commit 4567a92 (line numbers are of that commit) and two
played scores; they heard nothing. 84 findings: 81 confirmed by a second pass of the same model, 3 uncertain; 1 more was refuted. Check each against the source, and
by ear, before changing anything. The panel: `/home/jyrki/lenses/runs/swing-2026-12-30/panel.json`. Priority 0 .. 1, severity 0 .. 5.

## Checked afterwards

Measured in the engine's sound (alto 1 and the clarinet alone, no room, no record, the first 13 s of the tune):

- T133a5bea, right: alto 1's Bb4 on beat 3 of bar 1 is let go as it begins, and it is silent until bar 2. `tell()` matches a note-off by key only.
- T18cb6fb6, right: all six of alto 1's notes of 0.88 s and longer fall 150 to 310 cents within 0.15 s after their end; the clarinet's do not.

Read in the source, right:

- T648f1776 (closed and open hi-hat on one beat), Te60c39ee (the dances' two-bar pattern has a counter of its own), Tca93780a (beat 3 of a one-chord bar is always the
  fifth), T247ea246 (one swing share for all: 0.585, 1.4 : 1, at energy 0.8), Tc07be78e (-33 cents belongs to the minor third, 7:6, not to the sixth), T94a8d765 (note
  ends are sent early by the speaking time, 0.040 and 0.060 s), Td7ae7962 ("du-dat": 0.17 s, then 0.30 s), T17e5723b (an ending asked for in the last A comes after the
  brass's peak), Te04cc63e (behind singers the trombones have the shout's figure).

The others were not checked again.

## Done afterwards (2026-12-30)

All eleven above, in `swing/engine.cc`, `brass.h` and `barbershop.h`: T133a5bea, T18cb6fb6, T648f1776, Te60c39ee, Tca93780a, T247ea246 (the hi-hat's skip note only, at most
0.025 s later than the reeds' eighths), Tc07be78e, T94a8d765, Td7ae7962, T17e5723b, Te04cc63e (the last A only). The rest is open.

## Findings

1 of 1 by hash. Instruments: pajupilli swing. 25 reviewers, 84 findings, 1 more refuted by the checker. Run: `/home/jyrki/lenses/runs/swing-2026-12-30/swing/`.

### T133a5bea Inner saxes fall silent for a whole note whenever their part repeats a key across a joined melody step

- Where: `swing/engine.cc:807-807`; defect, priority 0.83, severity 4.2, confirmed, 2 reviewer(s)
- Claim: When two melody notes are joined and a harmony player has the same key under both, the first note's late note-off (12 ms after the second note's start) releases the second note. Three of the five reeds are then missing on beat 3 of bars 1 and 5 of every reed-led A in the default Miller voicing. Two are missing on the bridge's last long note.
- Consequence: The five-part section collapses to a bare octave (clarinet and tenor) in the tune's first bar, comes back on the push, and does it again four bars later in every reed-led A. The bridge's half cadence loses its seventh and fifth. A listener hears the harmony drop out in the best-known spot of the tune, where the section should be saying one word together.
- Suggested: Make a note-off belong to its own note. Give Event a serial number per seat, set at the note-on and carried by its off, and ignore an off whose number is not the seat's current one. The smallest form: store the time of the last note-on in Player and, in tell(), ignore an off for the same key that arrives under 30 ms after it. The re-strike at line 937 already tongues the repeated note, which is right for an inner voice under a slurred lead. Do the same before p.mouth->stop(e.key).
- Done when: Print the played score again. Every melody note of the reed-led chorus must have five players in Miller voicing, with equal lengths within 0.03 s; at 17.147 alto 1 Bb4, alto 2 Ab4 and tenor 1 F4 must appear with about 0.42 s, and at 75.819 alto 2 and tenor 1 with about 1.21 s. A/B the first 10 s of the first A (15.8 to 26 s).

### T880c9cc2 Clicking a new place does nothing audible for up to about 80 s, and nothing by the button says so

- Where: `swing/page.html:264-265`; defect, priority 0.51, severity 3.3, confirmed, 1 reviewer(s)
- Claim: Choosing a place while the band plays changes no sound until the next glimpse (half a bar, at default humour only at bars 16 and 32) or the next return after bar 32. The page shows only the new button pressed and its story text, as if it were already playing.
- Consequence: The 27 places are the page's best toy, and the first thing a newcomer clicks. I click Farm, hear the same train and saxophones, click Wolves and hear the same, and decide the buttons are decoration. The openings the owner calls the fun part are missed by the people they would win.
- Suggested: In the place button's onclick: if playing and the opening is sounding (barWas from 32 to 63), also send `tell({ from: -1 })`, so the new opening starts at the next bar. If a chorus is sounding, leave the tune alone and add to #placed a line such as 'Comes in after this chorus, in about 40 s' (from (32 - barWas) * 240 / set[0]), with a small button 'Hear it now' beside it that does what Opening does. Remove the line when a bar of 32 or more is shown.
- Done when: Press Play, click Farm at 5 s: the cock is heard within about 4 s. Click Wolves at bar 5 of the chorus: a waiting time appears beside the place text, and 'Hear it now' gives the owl and howl within about 4 s. Without pressing it, the tune is not interrupted.

### T247ea246 One swing ratio for the whole band: the hi-hat's skip note is as straight as the reeds' eighths, only 1.4:1 at 156

- Where: `swing/engine.cc:473-474`; gap, priority 0.51, severity 3.3, confirmed, 1 reviewer(s)
- Claim: Every off-beat eighth of reeds, brass, bass figures and hi-hat is placed with the same share, gParam[kSwing]. The drummer therefore never swings wider than the horns, and at fast tempi his ratio is far under measured drummers'. The share follows energy only, so moving the tempo knob leaves the ratio unchanged.
- Consequence: From about 140 a minute the hi-hat, the only part that states the swing all the time, sounds close to even eighths. The dance-floor setting loses its lift just where dancers want it, and the reeds have no wider swing to lie against.
- Suggested: Give rhythm() a time function of its own for the hat's skip and the bass figures' off-beats. Its share is r/(1+r), with r from the drummer's curve at gParam[kTempo], but at most 0.025 s later than the reeds' off-beat (the full curve would be 44 ms later at 92 and 31 ms at 156, beyond the 20-30 ms at which Hihat.md 2.2 says groove suffers). That gives about 0.678 at 92, 0.65 at 156 and 0.613 at 197. Keep the accents of hitsOf, which are struck with the brass, and the fills under the reeds' pickup on the present `time`. Keep kSwing as the horns' share and scale the hat with it, so that a straight setting stays straight. Leave the bars with passage_.even at 0.5.
- Done when: In the played scores the hat's skip falls at 0.67-0.69 of the beat at 92 and 0.64-0.66 at 156, never more than 25 ms after the reeds' written off-beat, while brass accents and hat stay within 8 ms. A/B 15 s of the first A at energy 0.8, reeds leading, brass off: does the new one swing more without flamming?

### T18cb6fb6 The saxes do a three-semitone fall-off at the end of nearly every detached long note, while the clarinet lead stops clean

- Where: `swing/engine.cc:798-798`; defect, priority 0.50, severity 3.3, confirmed, 1 reviewer(s)
- Claim: reed() marks every note that is not joined to the next as a phrase end. pajupilli's saxophone player answers a phrase end, on a note of 0.25 s or more at velocity 70 or more, with an automatic fall of three semitones over 120 ms. So about ten notes in every eight bars end in a fall nobody chose, in the saxes only.
- Consequence: Under a lead that stops straight, four saxes sag in parallel semitones after nearly every dotted quarter, and after the tune's last long note, which should arrive. The taper makes it soft, so it reads as a drooping, untidy release rather than an effect. A fall-off is a special mark that a lead alto gives to one or two notes a chorus, with the whole section together. Here it is on everything, so it can mean nothing where it would be wanted.
- Suggested: Send kCuePhraseEnd = 0 from reed() by default, so releases are clean and together. Then use the existing fall on purpose: set the cue to 1 for all saxes on one chosen note only, for example the note at beat 6 of the last A (written 82, 1.75 beats, before a breath), and only when humour or energy is over the middle. If the seats' small lateness smears that one fall, give its note-offs one common moment.
- Done when: Solo alto 1, record=0, room=0, front=0, bars 1 to 8. Track the pitch in the 150 ms after each note-off: no drop over 50 cents except on the chosen note, where all four saxes drop about 300 cents within 20 ms of one another. A/B 20 s of the first A with the band.

### Te04cc63e In the singers' last A the trombones play the band's whole shout figure on top of the tune, at one flat level

- Where: `swing/engine.cc:544-551`; defect, priority 0.48, severity 3.2, confirmed, 2 reviewer(s)
- Claim: Behind singers the last A uses the same kShout table as the full band's shout. It is only moved down an octave and capped in weight. The trombone lead then lies at or above the sung melody on every one of its 14 notes, attacks with it in unison several times, and has no dynamic shape.
- Consequence: The two singers come together for the first time in the song's climax, and three trombones tap out the tune's own accents at their pitch, 14 times in seven bars. That sounds like a shout played too softly, not a background: it neither leaves the singers alone nor lifts them. Their final held note is covered by a line climbing 4 to 9 semitones above it.
- Suggested: Give `behind` a table of its own in brass.h, used where eight == 3 instead of kShout. Use two or three entries of held() guide tones (46..65), only under the long notes: beats 6.5-7.75, 12.5-14.25 and 25-27.5, at weights -2, -1 and 0 before the -6, so that it grows. Nothing should attack on the tune's own pushes (2.5, 10.5, 17.5, 21.5). When the singers have the tune, apply the same rule of staying under the held note to kAnswers, whose 25.5-26.5 figure also climbs over the mezzo's last note.
- Done when: In the last A of the singers' chorus, no trombone key is at or above the simultaneous sung lead, no trombone attack falls within 50 ms of a melody attack, and there are at most 4 entries in the eight bars. A/B bars 25-31 at 92 a minute (about 18 s), old table against new.

### T34effb75 A song you have set up cannot be sent to a friend: the link carries nothing and reload forgets it

- Where: `swing/page.html:139-140`; gap, priority 0.41, severity 3.0, confirmed, 1 reviewer(s)
- Claim: The page keeps its settings only in the script's array `set`. There is no address fragment, stored state or copy-link button, so every link opens the slow train ride at 92.
- Consequence: The moment of sending is 'listen to this: a cha-cha-cha farm, joking, sung by a barbershop quartet'. What the friend gets is a page of some fifty buttons on its default song, and an instruction to click five things. Most will not. My own find is also gone when I reload.
- Suggested: Write the settings that differ from the opening ones into location.hash with history.replaceState whenever one changes, for example #place=12&dance=5&energy=0.6&humour=0.9&lead=2. Read them, clamped to each setting's range, right after line 139, before the controls are drawn. Apply 18, 14 and 15 first, as line 210 does, because they set others. Add a button 'Copy a link to this song' beside 'End the song'. A fragment also works for a file opened from a disk.
- Done when: Set Farm, Cha-cha-cha, humour 0.9, Singers and tempo 130 by hand, copy the link, open it in a fresh browser: the same buttons are pressed, the tempo shows 130, and Play begins with the farm's opening in cha-cha-cha.

### T648f1776 On-beat brass accents strike the hi-hat twice within milliseconds, closed and open; the closed stroke sometimes comes last and swallows the accent

- Where: `swing/engine.cc:867-881`; defect, priority 0.41, severity 3.0, confirmed, 1 reviewer(s)
- Claim: brass.h says a hat accent opens the hi-hat 'in place of what it would have had', but the engine only leaves out the skip note, not the stroke on the beat. For an accent on the beat (beat 7 of the second and of the last A, which is beat 4 of the bar) the closed 42 and the open accent 46 are both sent, a few ms apart in random order.
- Consequence: The same written figure gets a ringing hat with the brass one time and a dry closed tick the next, by chance rather than by the drummer's choice. When both sound it is an unintended flam. In both choked cases the brass's high note, the top of its 'du-dat', stands without its ringing cymbal.
- Suggested: In the hat branch of rhythm(), leave out the beat's own stroke when any hit has `h.hat > 0 && std::fabs(h.at - b) < 0.1`, as `taken` does for the skip note. Still draw the random numbers as before, so that the three copies stay in step.
- Done when: Write out the hat's events for the second and last A with ten seeds: at beat 7 of the part there is exactly one hat event, a 46, and no 42 within 0.05 s of it. Listen to the first four bars of the last A: the hat rings with the brass on beat 4 of the second bar every time.

### Te60c39ee The two-bar dance pattern is not tied to the tune's bars, so the clave (3-2 or 2-3) and the tango's 3-3-2 fall on either bar by accident

- Where: `swing/engine.cc:888-888`; defect, priority 0.41, severity 3.0, confirmed, 1 reviewer(s)
- Claim: dancing() picks the pattern's first or second bar from a private counter, patternAt_, which only counts bars played in a dance. It is never reset or aligned to bar_ in begin(), from(), play() or at a song's end. After several ordinary actions the claves' three-side falls on the tune's even bars and stays there for the rest of the song.
- Consequence: A rumba's claves are 3-2 in one performance and 2-3 in the next, over the same tune. In a tango the four hard beats and the 3-3-2 bar change places, so the snare's drag at 7.5, meant to lead into each new two-bar phrase, lands in the middle of it. A dancer or musician who has learned the phrase hears the rhythm section 'crossed' for the whole song. It also makes any brass or melody written to the clave impossible, because its direction is unknown.
- Suggested: Drop the counter and take the pattern bar from the form. In write(), before rhythm(), set patternAt_ = between ? passageAt_ + (closes ? 1 : 0) : bar_, and use `patternAt_ & 1` without the increment in dancing(). Openings and returns have an even number of bars, and an ending begins in the place of an odd (0-based) bar, so the pattern runs through unbroken.
- Done when: Render a rumba, log the kClave strokes with sw_bar(), and check that every even 0-based chorus bar has claves at beats 0, 1.5 and 3 and every odd one at 1 and 2. Do it (1) from a fresh start, (2) after switching from swing to rumba in an odd bar, (3) after sw_from(5), and (4) in the song after an 'Amen' ending. All four must agree.

### Tca93780a Beat 3 is always the chord's fifth, so many bars sound root-fifth-same fifth and the sixth and octave are never walked

- Where: `swing/engine.cc:844-850`; defect, priority 0.41, severity 3.0, confirmed, 1 reviewer(s)
- Claim: In a bar on one chord, beat 1 is always the root and beat 3 always the fifth. Beat 2 is a coin toss between third and fifth. Half the time the fifth is therefore struck twice in a row by accident, and only two bar shapes exist before the approach note.
- Consequence: A bassist hears an exercise, not a line. The repeat comes on a weak beat and carries into the strong one, so it stalls the bar instead of building. The tune opens with four such bars in a row. The swing player's commonest shape on a sixth chord, 1-3-5-6, never comes, nor does root to octave.
- Suggested: Choose beats 2 and 3 together from a few shapes: 1-3-5, 1-5-3, 1-5-6 (the seventh on minor and dominant chords), 1-3-6, and 1-5-octave where it is in range. Do not use the previous bar's shape again. Prefer the shape whose third note lies within about 4 semitones of the approach note. Allow a repeated note only as a deliberate figure: both beats of a pair (1 1 5 5), at most once an eight. Where one chord lasts two bars, begin the second bar on the third or fifth instead of the root.
- Done when: Over a chorus of the played score, count the one-chord bars where beats 2 and 3 have the same key: 0, apart from the deliberate pairs. At least 4 different shapes occur, and no two neighbouring bars share one. A/B the first 11 s of the tune (15.8 to 27 s).

### Tc07be78e The quartet's minor sixth chord is tuned wrongly: the 7:4 correction sits on the sixth, not on the minor third

- Where: `swing/barbershop.h:46-46`; defect, priority 0.41, severity 3.0, confirmed, 1 reviewer(s)
- Claim: For kMinorSix the code lowers the sixth by 33 cents and raises the minor third by 16. The -33 belongs to the third (7/6 = 267 cents), and the sixth should be at -16 (5/3 = 884 cents). As written, the tritone between third and sixth is about 49 cents wider than the pure one, so the chord cannot ring.
- Consequence: In the singers' chorus the quartet carries the tune over Abm6 in bar 18, the most expressive chord of the bridge, with the lead on Cb, Ab and F. This chord is audibly sourer than plain equal temperament while the chords around it lock. It also affects the stacked Abm6 that opens ballads, and the Clarinet's Night and other minor-IV endings, when the quartet sings them.
- Suggested: Change the condition so that kMinorSix gives -33 for d == 3 and leaves d == 9 at kPure[9] = -16. Before centring the chord is then 0, -33, +2, -16.
- Done when: Print barbershop() cents for the bar 18 notes: third minus root -33, sixth minus root -16, tritone from sixth up to third 583 cents. A/B with the singers in front, bars 17 to 20 (about 10 s), rhythm section muted: the second bar's beating should slow or vanish.

### T9c45d9c8 One reed mixture for the whole song: every reed-led chorus is Miller voicing and the baritone never plays a note of the tune

- Where: `swing/engine.cc:768-777`; gap, priority 0.41, severity 3.0, confirmed, 1 reviewer(s)
- Claim: The reeds' colour is a page setting (default Miller) read afresh for every bar and never chosen by chorus or by eight. At that default the baritone is silent in all 32 bars of the tune in every chorus. In the other voicings he only ever has the melody an octave down, or drop-2's low voice.
- Consequence: The listener gets the clarinet-lead sound for 83 s on end, and again whenever the reeds come back. The bridge has no new reed colour, only trombones underneath. The most personal voice in an Ellington-style reed section, the baritone in its singing register, is modelled, seated and calibrated, and is never heard in the tune.
- Suggested: Keep the chosen voicing for the A parts and make one exception. When the front is 'in turn' and chorus_ == 1 (the whistler's chorus, where the reeds already get the bridge, engine.cc 661), give the bridge tune to the baritone alone. In reeds(), for that eight, fill the Section with -1, set s[kBaritone] = n.key - 24, pass first = kBaritone and more = about +2 dB. The bridge's written 72 to 83 then sounds 46 to 57 (Bb2 to A3), well inside the 37 to 69 that scenes_test.cc 20 allows him. The three trombones' held chord (brass.h held()) already lies above and around him, so baritone plus trombones becomes the mixture. If they cover him, lower the trombones there, not raise him.
- Done when: Render front=3 with the default settings. In the second chorus's bridge (about 151 to 172 s at 92 a minute) the note log shows only the baritone on the tune, keys 46 to 57, over three trombones, and by A-weighted level he is at least 3 dB above them. A/B 20 s across the join from the second A into the bridge, before and after.

### T8b851aec Joking setting: the place's gag and the late tenor land on the same instant, with no silence before them

- Where: `swing/scenes.h:704-709`; defect, priority 0.41, severity 3.0, confirmed, 1 reviewer(s)
- Claim: At humour >= 0.65 (not a ballad), both punch lines of an opening or return, the tenor who comes in late and the real thing answering in the break, are written at the same beat, 13.25 of the last four bars. In most places that is also the beat on which the band's last chord ends. There is no pause to set the joke up, and two jokes talk over each other.
- Consequence: With the slider towards joking, the listener hears a clutter at the end of the phrase instead of set-up, silence, surprise. The tenor (+2 dB) and the lamb or cuckoo mask each other, and the best gags on the page (the lamb among the wolves, the dropped tray) are half lost.
- Suggested: When joking, do two things. (1) Make the hole: cut the last note of the line that ends the passage so it stops by beat 12.75, and set the last bar's groove `until` to 1.0, so that nothing is struck on 13. (2) Have one joker only, at beat 13.5: either the place's sound or the tenor, never both (stage parity can choose). Shift the `stop`-based joke sounds by +0.25 beat with it. Sounds longer than 0.5 beat may ring into the pickup, as they do now.
- Done when: Print compose() for all places at energy 0.34, humour 0.8, stages 0 to 3. Between the last band note or rhythm stroke and the first joke event there should be at least 0.5 beat (0.33 s at 92), and exactly one joke event should start there. Then compare A/B the last 6 s of the opening plus 4 bars of the tune (about 17 s) for wolves, café and farm.

### T3417720b The drummer and rhythm section play the same behind a whistler or singer as behind the full band, and swell for a shout that is not there

- Where: `swing/engine.cc:816-883`; gap, priority 0.41, severity 3.0, confirmed, 1 reviewer(s)
- Claim: Whoever has the tune, rhythm() uses the same hi-hat strokes, the same growth per eight, the same lean and the same snare fills. Who has the tune changes only whether the brass accents are doubled. There is no change of touch for a soloist.
- Consequence: The clearest sign that a singer has stepped forward, the drummer going down to brushes or a closed hat and the four-to-the-bar becoming a cushion, is missing. The chorus change is heard only in the melody's colour, and the last A pushes at the soloist from below. The contrast that would make the next reed chorus feel big is lost too.
- Suggested: In rhythm(), let `solo = bar >= 0 && frontAt(4.0 * bar) != kReedsLead` and pass it through a leaky integrator like bassLean_, so there is no step in level. When solo: hat keys 43 and 47 for 42 and 46, with footNext at 0.3; growth's last eight about 0 instead of 4 with its rise halved; leanOf as in the first A; fills at half `full`, and only on beats where the singer has no pickup note. The whistler's bridge, which the reeds have, brings the sticks back by itself.
- Done when: With the same seed, front = reeds against front = whistled, bars 25-31: the mean bass, guitar and hat velocities behind the whistler are at least 4 steps lower, and the hat keys are 43 and 47. A/B the last 4 bars of the reeds' chorus against the first 4 bars of the whistler's (about 20 s, returns off): the change of touch is heard with no audible jump.

### T77a84c87 The lead man's melody is bent up to 29 cents off the band by the pure chord: a quarter tone lost within one bridge bar

- Where: `swing/barbershop.h:42-49`; defect, priority 0.41, severity 3.0, confirmed, 1 reviewer(s)
- Claim: barbershop() tunes all four men, the lead included, to the pure chord minus its mean. The melody's own intonation therefore jumps with the chord degree. In bar 2 of the bridge (chorus bar 18) the lead's top note is 20 cents sharp and his last note 29 cents flat, while guitar and reed pads hold the same pitch classes near equal temperament.
- Consequence: At the bridge's highest note the tune is heard sharp, then flat three beats later. The lead beats at about 5 Hz with the same notes in the saxophones and guitar. A chord that would ring unaccompanied sounds out of tune with a fretted, tempered rhythm section. Swing vocal groups with a band sang close to its pitch.
- Suggested: When the band plays, keep the lead near the band's pitch and shrink the purity. Scale all offsets by about 0.4, use the ordinary minor seventh and sixth (kPure's -2 and -16) instead of -31 and -33, and limit the lead's own offset to +-5 cents. Keep full purity only where the men sing with no pitched accompaniment.
- Done when: Run voicenotes.py for the lead (seat 13) over chorus bars 17 to 20: every melody note within +-6 cents of equal temperament, no man over +-12. A/B those four bars with the pads and guitar on: no 3 to 6 Hz beating on the bridge's top note.

### T92a4cbc3 In tango and paso doble the reeds keep swing's accents: beat three is swallowed and the off-beat after it is the heaviest note

- Where: `swing/phrasing.h:43-50`; defect, priority 0.41, severity 3.0, confirmed, 1 reviewer(s)
- Claim: A dance sets swing to 0.5 and shortens the notes, but touchOf/aloneOf do not know the dance. On-beat eighths still get -5 to -7 dB, long off-beat notes +4 dB, and quarters on two and four +1.5 dB. In a tango or paso doble the melody therefore leans against the marcato of its own rhythm section.
- Consequence: The reeds say 'doo-DAH' in even eighths over a marcato. It sounds like a swing band reading a tango with the swing taken out, not like a tango. The dancer's slow step on beat 2 and the bullfight march's downbeat get no weight from the tune. (In samba and rumba an off-beat push is idiomatic, so those can stay nearer to what they have.)
- Suggested: Give aloneOf a small 'on the beat' amount, 0 for swing, 1 for tango and paso doble, perhaps 0.4 for rumba, samba and cha-cha-cha, and blend towards: on-beat eighths +1, off-beat eighths -2, a long off-beat note +1, a long on-beat note +3, and quarters on one and three +1.5 instead of on two and four. Tapers, words (bondOf) and the top-of-phrase weight stay as they are. The exact dB are my taste; the direction (weight on the beat in a marcato) is the style's.
- Done when: Print touchOf's weights for bars 1 to 4 in a tango: the note on beat 2 of bar 1 should be no lighter than the one at 2.5 minus 1 dB (today about 8.5 dB lighter). Then an A/B of the first 8 bars (15 s) of tango and of paso doble, intro=0, reeds leading: does the tune step with the bass? Swing's weights must be unchanged to the last digit.

### T17e5723b "End the song" in the last A: the brass peaks on the very note that should be the calm arrival, then the band falls off a step

- Where: `swing/engine.cc:466-472`; defect, priority 0.41, severity 3.0, confirmed, 1 reviewer(s)
- Claim: A requested ending is acted on only when the part's eighth bar is written. The brass and the drummer play the seventh bar as if the chorus went on. In a reeds-led last A that bar holds the shout's loudest and highest notes, directly before an ending written to be soft.
- Consequence: Whoever presses the button during the bridge or the last A hears a climax and then a sudden small band, not a band coming home. That goes against two of the owner's settled points: endings are calm and "arrived", and there are no audible steps in level.
- Suggested: When ends_ is set and bar_ is 30 (the seventh bar of the last A), skip the Say entries from beat 25.5 on and the drummer's accents that belong to them, so the reeds arrive alone. In the same bar use no growth, and let the rhythm go down over its four beats by about half of the ending's first softer_. If the button is pressed after that bar is written, let the ending wait for the next A part, or accept today's behaviour. The second A's soft answer in the same place can stay.
- Done when: Render from bar 25 with the ending asked for at bar 26, reeds leading, endings "Once more", "Amen" and "Full stop". No brass note sounds after beat 24 of the part, and the rhythm section's velocities fall by no more than about 10 from one beat to the next. A/B, 15 s: bar 29 to the last chord.

### T013bdbeb Ballad phrases have as much silence between their notes as the medium bounce, or more: about 0.2 s after a dotted quarter and 0.27 s after an unbound quarter

- Where: `swing/song.h:32-32`; defect, priority 0.41, severity 3.0, confirmed, 1 reviewer(s)
- Claim: The shortening of notes is a share of their length, and `bounce` falls so little for a slow song that the silences grow in seconds as the tempo drops. The reeds' ballad line is separated like the bounce at 92, not sung.
- Consequence: In the quiet dance the section says 'daah, (hole), da' where a dancer expects one long breath to sway on. This is the main reason the slow song sounds like the medium one slowed down. Breaths at phrase ends lose their meaning because there is a gap inside almost every bar too.
- Suggested: Make bounce fall faster below the default energy only, e.g. `1 + (e < 0 ? 2.5 : 0.7) * e + 0.8 * h`. At energy 0.1 this gives 0.4: the dotted quarter's silence becomes about 0.10 s and the quarter's about 0.13 s. Weights, tapers, bondOf and everything at energy 0.34 and above stay as the owner settled them, so notes still get lighter and are not held like an organ's.
- Done when: Render energy 0.1, reeds lead, first A. In the event list the silence after the bar-1 dotted quarter is at most 0.12 s, and energy 0.34 is identical to before. A/B the first 4 bars (about 14 s): the phrase is heard as one breath up to beat 3 of bar 2.

### T94a8d765 Brass cut-offs are not together: trombones stop 20 ms before the trumpets, and every stab loses 40 to 60 ms of its sound

- Where: `swing/engine.cc:442-446`; defect, priority 0.41, severity 3.0, confirmed, 1 reviewer(s)
- Claim: put() sends every event early by the player's speaking time (0.040 s trumpet, 0.060 s trombone). That is right for an onset, but the same shift is applied to the note's end. A stab's end is a tongue stop that acts within 4 ms, so the sound ends 40 ms (trumpet) or 60 ms (trombone) before the intended moment, and the two sections cut 20 ms apart.
- Consequence: A section stab is judged by its cut-off. Here the bottom drops out before the top, so chords end thin, as trumpets alone. At fast tempos the off-beat accents are ticks with little pitch, weakest exactly where the shout should bite, and the trombones suffer most.
- Suggested: In blow(), put the release at `end + ms + band_[s].speaks` (or a little less, by the measured release lag), so that all six stop when the score says. Add a floor so that every stab sounds at least 0.09 s: end = max(end, on + 0.09), limited to 0.01 s before the next brass note of that player.
- Done when: Render trumpet 1 and trombone 1 separately, dry, at 92 and at 156. For the last-A stabs, measure the time each falls 20 dB under its peak: the difference is under 8 ms on average (about 20 ms now). At 197, every off-beat stab stays within 10 dB of its peak for at least 0.08 s.

### Td7ae7962 The band's word "du-dat" comes out backwards: the first note is clipped and the second is nearly twice as long

- Where: `swing/brass.h:66-79`; defect, priority 0.37, severity 3.4, confirmed, 2 reviewer(s)
- Claim: brass.h says the figure is "du-dat", the second note shorter and heavier. In the figures that go off-beat to on-beat (6.5/7 in both tables, 25.5/26 in both), the first note sounds 0.17 s and the second 0.30 s. A gap of about 0.07 s separates them, because every note under 0.8 beat gets the same 0.72 cut. The 13/13.5 figure also ends on the longer note (0.30 then 0.32 s). Only 23/23.5 in the second A plays long-short as described.
- Consequence: A lead player wants the first note full and leaning into a short, fat second one. Here the listener hears "dit-daah": the pickup is pecked and the accented note is left hanging. The snap that makes a section figure swing is missing from the brass's most repeated gesture, in both the second A and the shout.
- Suggested: Set the sounded length by the note's role, not by one factor. If another Say begins where this one ends (y.at + y.len == next.at), sound about 0.95 of it with taper near 0 and no tongue stop. If it is the last of its figure and a stab, stop it by the tongue at a fixed length of about 0.36 beat, whether on or off the beat, with a floor of about 0.11 s sounding. At 92 that gives about 0.22 s then 0.23 s with no hole; shorten the second to about 0.30 beat for a harder "dat". Leave the 26.5 note as it is.
- Done when: In a new played score at 92, the F5 to Ab5 pair at beats 6.5/7 shows a first note of at least 0.21 s, a gap under 0.02 s, and a second note no longer than the first plus 0.01 s. A/B listen to 82 to 97 s of the opening page (the last A), old against new.

### Tf14b1970 The brass says the same thing in every chorus, and in the default order its one shout comes in the first chorus

- Where: `swing/brass.h:65-81`; gap, priority 0.33, severity 3.4, confirmed, 5 reviewer(s)
- Claim: What the brass plays depends only on the eight, never on the chorus, and the drummer's growth also restarts each chorus. With the reeds leading, every chorus has the same notes at the same weights. With the default 'in turn' front, the full brass shouts only in chorus 1 of each 3, and the next two choruses fall back to soft trombones.
- Consequence: A listener who stays past the first chorus hears the peak at a minute and a half and nothing beyond it. With the reeds leading, a second and third chorus are exact repeats of the brass part. Head arrangements work the other way: a new riff is added each time round until the last chorus is the biggest.
- Suggested: Give sayingOf the chorus number (chorus_, 0 to 2). With the reeds leading: chorus 0 has the last A 3 dB softer, without the top C (84) of the tag; chorus 1 is as now; chorus 2 also brings the last A's figure, softly, into the first A, so the brass no longer rests there. In the 'in turn' order, let the band take the last A of the singers' chorus (frontAt: c == 2 and eight == 3 returns kReedsLead, the same kind of exception that already gives the reeds the whistler's bridge), so the cycle ends on its loudest eight.
- Done when: Render three choruses with the reeds leading: the played scores of the three last As differ, and A-weighted brass level in the last A rises from chorus to chorus by about 1.5 to 3 dB. In the default order, the loudest eight of a three-chorus cycle is the last one. A/B the last A of chorus 1 against that of chorus 3 (20 s each).

### T75eac781 The last A is note for note the first: the tune has no climax or payoff of its own

- Where: `swing/tune.h:58-62`; gap, priority 0.33, severity 2.7, confirmed, 1 reviewer(s)
- Claim: All three A parts use the same kA array, so bars 25-31 of the tune repeat bars 1-7 exactly. The melody's highest note, written 83, comes only in bar 18, in the bridge. Nothing in the last A reaches it or answers it.
- Consequence: After the bridge the listener gets the same 21 s (at 92) for the third time in one chorus. The song stops rather than arrives, and most plainly so in ballads, dances and the sung chorus, where no shout covers it.
- Suggested: Give the last A its own bars 29-30 (beats 16-24 of the part) and leave the rest as it is. In E flat as written: {16,1.5,79},{17.5,.5,75},{18,1,82},{19,1,79}, {20,1.5,80},{21.5,.5,77},{22,.5,83},{22.5,.5,80},{23,1,77}, then the old {24,3.5,75}. The turn C flat-A flat-F is the bridge's bar 2 (83, 80, 77) coming back, over B flat 7 as its flat ninth. closeUnder already voices it as a passing diminished chord (83, 80, 77, 74). The top stays at 83, so kKey and the alto's range hold. The home note and the endings are untouched, and the brass shout's off-beats at 17.5, 19.5, 21.5 and 23.5 still fall on chord notes with it. In chorus(), choose this array when e == 3.
- Done when: The highest note of the last A equals the bridge's (written 83), and reeds_test passes for every voicing and the quartet. A/B of bars 25-32 (about 21 s at 92), in the reeds' chorus with brass and again as a ballad: the listener can tell from the notes alone that this is the last A.

### T60133425 In a ballad the dance time stops between choruses: the return's first bar has no rhythm section, and the next three have six strokes in all

- Where: `swing/scenes.h:692-694`; defect, priority 0.33, severity 2.7, confirmed, 1 reviewer(s)
- Claim: compose() gives a ballad's return between choruses nearly the same groove as its free-time opening. Bar 1 has nobody. Bars 2 and 3 have the bass on 1 and 3 only. Bar 4 is cut at beat 1.5. The guitar and bass drum never play in the return.
- Consequence: A couple in close hold in the middle of a slow foxtrot loses the pulse for over four seconds and has almost none for about 14 s, once every chorus. The floor stands still or drifts, then has to find beat 1 again. A free opening is welcome because nobody is dancing yet. A return is in the middle of the dance.
- Suggested: Keep the present groove for `starts`. For a ballad's return use {kAllPlay, 4} in bars 1 to 3 and {kAllPlay, 1.4} in bar 4, as the medium songs have. rhythm() already plays the ballad's softer velocities. If it covers the clarinet, drop the guitar in bar 1 only and keep bass, hi-hat and bass drum.
- Done when: Render energy 0.1, scene 0 ('only the band') and scene 11 (fireplace), from the last two bars of a chorus through the return to bar 2 of the next. In the event list no gap between rhythm strokes exceeds one beat before the last bar's hole. A/B 20 s: can you step slow-slow-quick-quick through the join?

### Td7f48fed The record's hiss and ticks go on for ever after Stop and after the last chord

- Where: `swing/engine.cc:388-393`; defect, priority 0.33, severity 2.7, confirmed, 1 reviewer(s)
- Claim: The shellac noise does not depend on whether the band plays. After Stop, and after a song is over, the page keeps sending hiss and about five ticks a second for as long as it is open, at the default record setting of 0.8.
- Consequence: endings.h:1-3 promises 'a silence in which something new can begin'. What follows the last chord instead is an endless run-out groove, and pressing Stop does not make the page silent. On headphones, crackling from a stopped page sounds like a fault, and it spoils the calm of the ending the owner asked for.
- Suggested: In Record::block, multiply only the noise (hiss and tick_) by a presence value that goes to 1 while playing_ and to 0 otherwise, through the same kind of leaky integrator as now_, with a time constant of about 0.7 s. The band's reverberation tail keeps the record's tone, and the groove fades like a lifted needle. While the song plays nothing changes. Bringing it up from 0 at Play also gives a short groove lead-in before the first note if nextBar_ is set 0.6 s ahead instead of 0.15 s.
- Done when: Render with record 0.8, stop at 20 s and go on to 30 s: from 25 s on the level is under -90 dBFS, with no step or click at the stop. A render without a stop has the same noise level as before while the band plays. Listen to the last 10 s of an ending: the groove fades after the chord, not with it.

### Tac034ba8 Bar 16 turns back to the tonic, then the bridge starts on IV: the I7 that should lead into it is missing

- Where: `swing/tune.h:35-45`; gap, priority 0.33, severity 2.7, confirmed, 1 reviewer(s)
- Claim: All three A parts share one 16-chord table ending Fm7 Bb7 (written key). At bar 16 this dominant points to E flat, but the bridge opens on A flat 6. No E flat 7 occurs anywhere in the chorus, so the largest harmonic move of the form is unprepared.
- Consequence: In every chorus the listener hears the same turnaround a second time, as if a third A were coming, and the bridge then begins without a pull into it. The new trombone entry at bar 17 loses the D flat to C (sounding B to B flat) resolution that would make it feel like an arrival.
- Suggested: In chordAt(), for bar 16 only (eight == 1, half & 15 equal to 14 and 15), return written {10, kMinorSeven} and {3, kSeven}: Bbm7 Eb7, sounding Abm7 Db7. For the glimpse in that bar, set glimpse_.chords to the same two chords in engine.cc after glimpse() returns. Its call notes C, Eb, F, G, Ab and Bb are all chord notes, 9th, 11th or 13th of Bbm7. The one worth changing is the big engine's D, which should be D flat there. Leave the tune, bars 8 and 32, and the endings as they are.
- Done when: In the played score of bar 16, guitar and reeds sound Abm7 on beats 1 and 2 and Db7 on beats 3 and 4, then Gb6 at bar 17. A/B of bars 13 to 20 (about 21 s at 92): the bridge should sound led into. Bars 8 and 32 are unchanged.

### T1d9d6ca4 The rhythm section never stops inside the chorus: 32 bars without one break for a dancer to catch

- Where: `swing/engine.cc:511-511`; gap, priority 0.33, severity 2.7, confirmed, 1 reviewer(s)
- Claim: In every bar of every chorus, the bass, guitar, hi-hat and bass drum are told to play all four beats. No stop-time or break exists in the tune; breaks occur only in the openings and returns.
- Consequence: The hit that dancers wait for is missing. The last A, the chorus's peak, arrives on an unbroken carpet of four, so it is felt as 'louder' and not as a landing.
- Suggested: In bar 24 (index 23, the last of the bridge), pass `{kAllPlay, 2}`: the band plays one and two, then beats three and four hold only the reeds' pickup (30.5, 31, 31.5) and the snare fill. Let the fill through the `h.at >= g.until` test in the hits loop (line 879), and leave out the open hi-hat skip note at 1.5, which would ring about 0.9 s into the hole at 92. Everyone lands on beat 1 of bar 25. Use it for swing above the ballad range only, and in the same place every time, so that dancers learn to expect it.
- Done when: In the played score there is no bass, guitar or hi-hat onset between beat 3 of bar 24 and beat 1 of bar 25, and all of them play on that beat 1. A/B listening: bars 21 to 28 at energy 0.34 (21 s) and at 0.75, with and without the break.

### T6d54d59b 'Alone' on a singer, the whistler or a trumpet gives long silence that looks like a broken page

- Where: `swing/page.html:218-235`; defect, priority 0.33, severity 2.7, confirmed, 1 reviewer(s)
- Claim: With the opening settings, 'Alone' on a player who is not due yet mutes everyone else and leaves silence (only record hiss) for 25 s to over 3 minutes. The page gives no sign that the player is waiting for an entry.
- Consequence: A newcomer wants to hear the mezzo or the trumpet, presses Alone in the first minute and gets nothing. The natural conclusion is that the sound has crashed, and the tab is closed. 'Alone' is the most inviting control on the bandstand, and it fails for 11 of the 23 seats early in the song (whistler, five singers, trumpets, two of the... all the brass before 41 s).
- Suggested: When Alone is pressed on a seat with heard[k] < 0, say so in that seat's key field or in #note: 'The mezzo sings in the third chorus. Hear her now?' For the whistler and the singers, let the offer set 'Who has the tune' to Whistler or Singers (set[11] = 1 or 2, drawLead()), which the engine takes up from the next bar. For the brass, offer `from: 24` (the last A), where all six play. Do not change the lead without being asked.
- Done when: Press Play, then Alone on the Mezzo at 20 s: a visible sentence says when she sings, and accepting the offer makes her heard within the next eight bars. The same with the 1st trumpet: accepting gives its first loud note within about 7 s.

### T8fa3b903 Reed pads lie on and above the mezzo's melody: same octave, clarinet on top, while four men already hum behind her

- Where: `swing/engine.cc:673-688`; defect, priority 0.33, severity 2.7, confirmed, 1 reviewer(s)
- Claim: In the singers' chorus, from bar 17 on, the reeds' pads take their top note from MIDI 64..71 and fill the octave below it. The mezzo and the quartet's lead sing the tune at 58..69. The pad is therefore in the singer's own register, usually with its top note at or above hers. In bars 21-24 this comes on top of the quartet's humming.
- Consequence: The listener hears the canary sink into a block chord just where the bridge should be hers. Her line is masked by sustained tones on its own pitches, and the ear takes the clarinet on top for the melody. Lowering the pad's level helps only partly, because the clash is one of register.
- Suggested: In pads(), for f == kDuet: (a) rest the reeds in the mezzo's four bars of the bridge (turn 5), where the men hum already; (b) elsewhere leave out the clarinet and both altos, and give tenor 1, tenor 2 and baritone the guide tones that held() in brass.h already finds (46..65). Cap the top voice at least 3 semitones under the lowest melody note of that half bar, dropping a voice where there is no room. Leave the whistler's pads as they are.
- Done when: List the sounding keys in bars 17-32 of the singers' chorus: at no moment is a pad note at or above the melody note being sung, and in bars 21-24 only one group (hum or reeds) sustains. A/B bars 21-24 at 92 a minute (about 10 s): can the mezzo's tune be written down at first hearing?

### T6af25d6e No solo chorus: the fourth chorus is the first one again, note for note, where a clarinet should take sixteen bars

- Where: `swing/engine.cc:656-662`; gap, priority 0.30, severity 3.3, confirmed, 1 reviewer(s)
- Claim: Only three parties can have the tune (reeds, whistler, duet). They rotate modulo 3 over one fixed note list, so no chorus contains an improvised or even varied line, and every fourth chorus repeats the first one's melody and voicing exactly. With 'the reeds lead' this happens in every chorus.
- Consequence: A listener who stays past the third chorus hears the arrangement start over. Nobody in the band steps forward to say something of his own, which swing listeners wait for. The brass and pads, written to sit behind a soloist, never have an instrumental soloist to sit behind.
- Suggested: Make the smallest honest form: 16 bars, not 32. Every second time the reeds' turn comes in kInTurn (chorus 4, 10, ..), split it: first and second A = clarinet solo over the pads; bridge = the reeds' tune with the trombones, as now; last A = the written shout. In frontAt return a new front kClarinetSolo for eights 0 and 1 of that chorus. It needs its own round counter, because chorus_ is modulo 3 and also drives the places' stories. The soloist's pickup is beats 30 to 32 of the chorus before. brass() then already treats him as someone to stay behind (`behind`, engine.cc:531). Offer the same front on the page as a choice. Draw the solo's random numbers in write() in all three parts, whichever part sounds it, or the three cores lose their agreement.
- Done when: Render 'in turn' without scenes for 6 choruses and list the clarinet's notes: chorus 4 bars 1-16 differ from chorus 1, its bridge and last A are the written tune, and another seed gives another solo. A/B 20 s across the start of chorus 4, old and new: which one makes you want to go on listening?

### Tef81ba49 The singers never stretch the time: 'at ease' is a constant 20 ms, so mezzo and lead sing the written rhythm exactly, every chorus

- Where: `swing/engine.cc:715-717`; gap, priority 0.30, severity 3.3, confirmed, 1 reviewer(s)
- Claim: A solo voice's timing is the swung grid plus a fixed 0.020 s for each note. There is no delay within a phrase, no catching up, no lengthened word and no random part. The rhythm is the same in every phrase and every chorus.
- Consequence: A listener hears a voice reading the saxophones' part 20 ms late, which is a constant offset and not a feel. Around 1940 the singer's back-phrasing over a steady band is much of what makes a vocal chorus swing. Without it the vocal chorus is the squarest of the three fronts.
- Suggested: In say(), for kMezzo alone (turns 1, 3, 5) and for kMainMan only when nobody sings his rhythm with him, add a lag that depends on the place in the phrase. Use 0 on the first note, rising to 0.15 to 0.25 beat (about 100 to 160 ms at 92) by the middle, and back to at most 20 ms on the phrase's last long note. Move each note's end with the next note's start, so that joined notes stay joined. Draw the size once a phrase from mind_ (0.5 to 1 of it), smaller at high energy. Leave the homophonic quartet and the last-eight duet on the grid.
- Done when: List onset minus swung grid for the mezzo's bars 5 to 8 and 13 to 16. It should rise to 100 to 160 ms, return under 30 ms at the last long note, and differ between the two phrases. A/B 10 to 20 s of bars 5 to 8 over the rhythm section: she leans back and lands with the band.

### Tc313def6 Every chorus and every singer states the same notes: nine identical A parts in under five minutes, and no paraphrase

- Where: `swing/engine.cc:692-699`; gap, priority 0.30, severity 3.3, confirmed, 1 reviewer(s)
- Claim: The tune is built once (`tune_(chorus())`) and used unchanged by reeds, whistler and singers. One round of three choruses therefore plays the same A nine times, and the round then repeats until the song is told to end. A soloist never varies the tune.
- Consequence: By the whistler's chorus the listener already knows every note, and he adds only a colour. Embellishing the melody is what a soloist of the time was in front of the band to do. The song wears out in its second chorus, whichever place, mood or dance was chosen.
- Suggested: Start with the whistler's second A, which is the cheapest place because he needs no voicing. Let him pull three downbeats half a beat early over the bar line. As written, bars 1-4 become: {0,1.5,79},{1.5,.5,77},{2,.5,75},{2.5,1,79},{3.5,2,76},{5.5,.5,79},{6,1.25,82},{7.5,2,80},{9.5,.5,79},{10,.5,77},{10.5,1,80},{11.5,3,77},{14.5,.5,74},{15,.75,72}. Bars 5-8 stay as they are. Make it chorus(which) in tune.h, keep one vector for each of the three choruses, and index by chorus_ where tune_ is read; the hand-over at lines 491-495 already sets chorus_ for the pickup. If the reeds later get anticipations too, voice such a note with the chord of the beat it anticipates, not chordAt(n.at).
- Done when: In a rendered score of the whistler's chorus, his second A has three notes sounding across a bar line and his first A has none. A/B of bars 9-16 of that chorus (about 21 s at 92): the tune is still recognised at once and sounds like a person's own way of saying it.

### Tca4b7445 The brass is silent in all five dances: give each one short figure on its own rhythm, such as 'cha-cha-cha' in the tune's gaps

- Where: `swing/engine.cc:526-528`; improvement, priority 0.30, severity 3.3, confirmed, 1 reviewer(s)
- Claim: Six brass players sit out every bar of tango, samba, rumba, paso doble and cha-cha-cha. The machinery that would play a figure (Say tables, tutti, blow, stabs ended by the tongue) already works for any table and is gated only by the dance test.
- Consequence: Choosing a dance makes the band smaller and flatter: nothing answers the reeds and the last A does not rise over the first. The listener loses the brass punches that are the most recognisable feature of a big band playing a Latin number.
- Suggested: Let sayingOf take the dance and add one small table each, in the keys of tune.h's E flat.
Cha-cha-cha, second and last A: stabs {7,.5,82},{7.5,.5,82},{8,.5,80} and {23,.5,80},{23.5,.5,80},{24,.5,79}. These are 'cha-cha-cha' on four-and-one, over E dim to F minor 7 and B flat 7 to E flat 6, all chord notes.
Tango: trombones only, stabs on the 3-3-2 of every second bar (4, 5.5, 7 from each pair's start), third and seventh of the chord by held().
Paso doble: trumpets in the last A on 0, .5, .75, 1 of bars 2 and 6, as a fanfare on the snare's own rhythm.
Rumba and samba: the bridge's held trombones as they are, and nothing more at first.
Keep the second A about 5 dB under the reeds and the last A about level with them, as in swing. Behind a soloist keep only the soft trombones. Tie the pattern to bar_ first, or the tango's figure can cross its own bass.
- Done when: Render a cha-cha-cha at energy 0.5, reeds leading, bars 25 to 32 (about 15 s), with brass=0 and brass=1. In the event log the brass's onsets at beats 3, 3.5 and 0 must coincide within 15 ms with the congas (3, 3.5) and the bass (0). By A-weighted level the stabs are within 2 dB of the reeds. A listener should be able to say 'cha-cha-cha' with the brass at first hearing.

### Tecfa82a8 The pads behind a soloist use the clarinet's own seat, so a clarinet solo would have no player and no room above its background

- Where: `swing/engine.cc:682-688`; risk, priority 0.30, severity 2.5, confirmed, 2 reviewer(s)
- Claim: Whenever the reeds do not lead, pads() voices its chords with the page's voicing. In Miller, the default, that puts the pad's top note on the clarinet. A clarinet solo laid over the existing background would share one seat with it, and by the page's own numbers the clarinet would be only about as loud as the four chord players together.
- Consequence: The first attempt at a solo would give a chopped line that jumps to the pad's top note every bar or half bar. With the seat freed it would still be a clarinet level with its accompaniment, against the owner's rule that a soloist is never under it.
- Suggested: In pads(), when the front is the clarinet solo, voice for alto 2, tenor 1, tenor 2 and baritone only. Take the four seats and keys as stack() does (kReedsUp), or use closeUnder(top) on the first three and the root or fifth in the baritone. Leave both kClarinet and kAlto1 silent. Keep the pad's top at or under concert B4 (71, as now) and the solo mostly above it; a low-register phrase only where the pad rests. Start the solo at +5 to +6 dB through `more`, and set it by the meter. In the second A let the trombones' existing soft answers sound only in the soloist's rests.
- Done when: In the played score no pad note is on clarinet or alto 1 in the solo's 16 bars. Render the clarinet alone and the pads plus trombones alone over the same 8 bars: the clarinet is at least 4 dB (A-weighted) over their sum while it plays.

### T619417e1 The bass has no two-beat chorus: it walks the same four from bar 1 to the end, whoever leads

- Where: `swing/engine.cc:838-856`; gap, priority 0.27, severity 2.4, confirmed, 2 reviewer(s)
- Claim: In the swing dance above ballad energy, every bar of every chorus is four plucked quarters. The line-making reads neither chorus_, the eight, nor who has the tune, so nothing in the bass marks the form.
- Consequence: A dancer gets no lift when the band goes into four, because it was in four from the first bar. Holding back in two and then walking is one of the strongest and cheapest builds a rhythm section has, and it is common practice in foxtrots of the period. The soft whistled chorus also has the same busy bass as the brass shout.
- Suggested: Reuse the ballad branch. When bar >= 0 and energy is below about 0.6, play in two in (a) the first A of the first chorus and (b) the first two A's of the whistler's chorus. Play beats 1 and 3 only: the root on 1; on 3 the fifth (above or below), or the new root if the chord changes there. Let each note ring about 1.7 beats. In the last bar of the two-beat stretch play all four beats, stepping into the next part's root. The guitar stays in four. Walk everywhere else.
- Done when: In a new played score of the opening page, the first A has 2 bass notes a bar in bars 1 to 7 and 4 in bar 8, and the second A has 4 a bar. A/B 20 s across the join of the first and second A (about 27 to 47 s): does the band lift when the bass goes into four?

### T2f65bef4 The bass drum's four-to-the-floor is equally soft in a first A, a shout and a fast song; growth and energy never reach it

- Where: `swing/engine.cc:875-875`; defect, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: Bass, guitar and hi-hat all add `harder` (energy plus the growth over the eight and the chorus) to their velocity. The bass drum's beats use a constant 30 +/- 3, so the pulse under the dancers' feet does not rise with the last A or with the song's energy.
- Consequence: When the brass shouts, the top of the band gets bigger and the floor does not. A lindy hopper leans on that bass drum: at energy 0.75 and in the last A it stays at the slow foxtrot's touch, so the climax is in the ears and not in the legs.
- Suggested: Give SoftKick strokes for 27 to 41 (kStrokes = 15; they are played once at start-up) and write `30 + int(3 * feel_.sym()) + harder` for swing outside ballads, clamped to 27..41. It stays 'felt more than heard' in the first A, and the last A gets the same rise as the bass and guitar. The one-velocity steps avoid any audible jump.
- Done when: Solo the bass drum over one chorus at energy 0.34. The mean level of the on-beat strokes should rise from the first A to the last by an amount that can be measured (aim for 2 to 3 dB), where today it is flat apart from chance. The level step between neighbouring velocities should be under 1 dB. A/B listening: the last 2 bars of the bridge and 6 bars of the last A at energy 0.75, 13 s.

### Te4fe294b The glimpse is the same joke, note for note, two or three times in every chorus

- Where: `swing/engine.cc:501-507`; improvement, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: The half-bar answers at the ends of the A parts do not depend on which A part they end. Within a chorus the second is an exact repeat of the first, and at a joking setting so is the third. The answering group also stays the same while the front does.
- Consequence: The first ah-OO-ga in the tune's hole is a surprise, the second is expected, and the third is wallpaper. This happens at humour 0.5 (the page's default) after about 40 s, and worst at the joking end, where the listener asked for more humour and gets more repeats.
- Suggested: Pass the eight to glimpse() and use the rule of three with what exists. The first glimpse in a chorus stays as now, sound and call together. The next has the sound alone on beats 0 to 1 and the call answering late, on beat 1 (notes from 1 to 1.75), so the band is caught out. At the end of the last A the band plays the call without the sound, because it has learned it: the reeds or quartet honk the klaxon's or phone's figure and the real one stays silent. When not joking, only the last two apply (eights 1 and 3).
- Done when: Render one chorus with the old car and one with the telephone at energy 0.34, humour 0.5 and 0.8, and list the notes and traps in bars 8, 16 and 32: no two bars may have the same set of onsets. A/B listening: bars 15 to 17 spliced to bars 31 to 32, about 13 s at 92.

### T42c56416 One root-position grip is slid about in parallel: the guitar's inner voices leap a fourth or fifth where they could stay or move a half step

- Where: `swing/engine.cc:857-864`; defect, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: Each chord is computed from its own root with no memory of the last, so the guide tones never lead. All three voices jump the same way at nearly every change of fifths, and the same grip is struck on all beats of a chord.
- Consequence: A musician hears a beginner's one-shape comping. The chords hop up and down the neck every two beats in bars 5-8 instead of a tenor line that creeps by step under the reeds. The guitar's root also doubles the bass on beat 1 of every chord. Leading by guide tones is standard rhythm-guitar practice; preferring a fifth in the low voice over the bass's root is my taste, though common.
- Suggested: Keep the last D-string and G-string keys, as slides_ does. For each new chord choose which guide tone goes on which string by least movement within 51 to 57 and 56 to 62. Then add the nearest chord tone on the low E string, preferring the fifth or root. The same three lines serve dancing() at 904-908.
- Done when: Print the guitar's keys for one chorus. The upper two voices' summed movement in an A part should be under 40 semitones (now 94), with no single move in them over 4 semitones inside a part. A/B bars 5-8 of the first A (about 10 s), with the guitar raised 6 dB.

### T13390dcd No skip, dead note or drop anywhere in the walk, though the bass model has a dead note ready

- Where: `swing/engine.cc:851-856`; gap, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: The walking bass plays only on-beat quarters of one length. It never puts an eighth before a beat, a muted thud or a dropped octave between them, not even at the ends of the eights where the drummer fills.
- Consequence: At 92 a minute a beat lasts 0.65 s, and an unbroken row of equal plucks over that gap sounds sequenced. The small thud or skip into a strong beat is where a gut-string bass makes people move, and here the bass leaves the swung eighth wholly to the hi-hat.
- Suggested: Add one soft swung skip note at `time(b + 0.5)`, about 14 velocity steps under the beat and 0.25 beat long, repeating the note just played. Shorten that beat's own note to end before it. Play it on beat 2 or 4 in about one bar in four, never two bars running, and always on beat 4 of bar 4 or 8 of an eight. Make half of them dead notes by a BassPlayer pointer kept as `hat_` is, calling `deadNext()` before the note. Leave them out behind the whistler and above about 170 a minute.
- Done when: The played score of a chorus has 6 to 10 off-beat bass notes, at the swung place within 10 ms, never in two neighbouring bars except at an eight's end. A/B 15 s of the second A with and without them: they should be felt as a push into the next beat, not heard as extra notes.

### T721a572e The bridge opens a window for two bars, then goes back to the A's rhythm and even quotes its bar 2

- Where: `swing/tune.h:29-33`; improvement, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: Five of the bridge's eight bars (3 to 7) begin with the A's own figure, a dotted quarter and an eighth. Bar 4 of the bridge is identical in pitch and rhythm to bar 2 of the A. The bridge's own idea, a long note with two eighths, is stated in its first two bars and dropped.
- Consequence: The ear gets the contrast for about 5 s (at 92) and is then back in the figure it has heard since the first bar. The bridge refreshes less than its harmony promises, and the last A returns to something that never went away.
- Suggested: Let bridge bars 3-4 rhyme with its own bars 1-2, one step lower, in place of the present six notes: {8,3,79},{11,.5,77},{11.5,.5,79},{12,2.5,82},{14.5,.5,79},{15,.75,76}. That is A flat-G-A flat-C flat-A flat-F answered by G-F-G-B flat-G-E, and all of it fits G minor 7 and C7 as they stand. The long notes also leave room for the held trombones to be heard. Bars 5-8 stay and lead back to the A.
- Done when: The 1.5 + 0.5 figure from beat one falls from 5 bridge bars to 3, and no bridge bar equals an A bar. reeds_test passes. A/B of bars 15-22 (about 21 s at 92): the bridge is heard as one long-breathed question and its answer.

### T1f16ceaf Every fill runs into a downbeat nobody marks: beat 1 of the bridge, the shout and the new chorus has no accent

- Where: `swing/brass.h:100-106`; gap, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: The drummer's fills in bar 8 of each part end on beat 4-and, and nothing in hitsOf() or rhythm() plays an accent on beat 1 of the next bar. The bass drum stroke there is the same soft one as on any other beat, and into the bridge growth() even lowers the rhythm section. The set-up has no landing.
- Consequence: At the most important seam, bar 24 to 25 where the full band comes in, the listener hears two or three snare taps that lead nowhere. The brass's first shout note comes only at beat 2.5, so the downbeat has no arrival. Dancers lose the sign that a new eight has begun. From a drummer's viewpoint the fill is only half of the figure; the stroke on 'one' is the other half.
- Suggested: In hitsOf, for `(bar & 7) == 0`, add one Hit at beat 0 with snare 0: hat 0.55 and kick 0.6 at bar 24, hat 0.35 and kick 0.35 at bars 0 and 16, and nothing or hat 0.2 at bar 8 (bars counted from 0). The existing code already opens the hat for vel > 74 and picks the harder kick stroke for vel >= 42. The ordinary hat stroke on that beat must be left out (see the finding on on-beat accents).
- Done when: Print hitsOf for bars 0, 16 and 24: each has a hit at beat 0. A/B the band from bar 22 to bar 26 at 92 a minute (about 13 s): the last A must be heard to arrive on its first beat, with the hat ringing from it and no jump in the level of the following beats.

### T9769ed2b The record's 'one ribbon microphone' is the sum of two microphones 2 m apart, so the players at the sides are comb-filtered and drop in the balance

- Where: `swing/engine.cc:233-234`; defect, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: The record makes its single channel as 0.5 (L + R) of a spaced pair 2 m wide. Anyone off the centre line reaches the two at different times, so the mono sum has notches in the direct sound. The guitar, bass, hi-hat and bass drum, seated furthest out, get the deepest ones; the lead at x = 0 gets none.
- Consequence: On the page's default sound the guitar's tick and the bass's attack are hollow, in a way that belongs to a stereo recording folded to mono. A 78 made with one microphone has no such notches. Moving the slider towards the record also quietly turns the rhythm section down against the first alto and clarinet.
- Suggested: Give RoomSpec a microphone half-spacing (default 1.0 m, so nothing else changes) used at room.cc:266, and set it to 0 for ballroom(). Two coincident patterns aimed 55 degrees out add up to exactly one forward-facing microphone, so the record's sum becomes a real single microphone. The ballroom end keeps its left and right by level (about 3.7 dB between channels for the guitar) and by the uncorrelated reverberation. If the ballroom end then sounds too narrow, try 0.1 m.
- Done when: Feed an impulse at the guitar's seat through the Room alone, take 0.5 (L + R) of the first 8 ms, and look at its spectrum from 100 to 1500 Hz: notches near 186, 559 and 932 Hz before, none over 2 dB after. Then A/B 15 s of the last A with record=1 and the guitar alone (solo=7), and again with the whole band.

### Tf17be826 The brass has no single voice: every answer is a full block, and the growl and mute it can already do are never asked for

- Where: `swing/engine.cc:544-552`; gap, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: When the reeds lead, each phrase in kAnswers and kShout is played by all six brass in tutti() voicing, open. No answer is ever given to one player with a character of his own, and neither HornPlayer's mute nor the flutter that serves as a growl is used anywhere in swing/.
- Consequence: The band answers the tune as a section but never as a person. A listener who loves Bubber Miley, Cootie Williams or Tricky Sam Nanton hears no voice talking back, and the humour this page is built on stays with the traps and never reaches the brass.
- Suggested: Leave the first answers of the second A (beats 6.5, 13 and 23) to the six. Give the last one, at beats 25.5, 26 and 26.5 (written 75, 79, 77), to trombone 1 alone, an octave down (sounding 61, 65, 63; his range is 41 to 70). Mute him with setMute(1), and open it to about 0.3 over the long note's first 0.25 s for the 'ya'. Growl with setFlutter(0.4) on the long note only. Reset both at the note's end. Make up the level of one muted man against six with `lift`, still under the reeds.
- Done when: In the second A the note log shows trombone 1 alone at beats 25.5 to 27.75. A spectrogram of the long note shows amplitude modulation at the flutter's rate and a mid-band peak near 2 kHz that weakens as the mute opens. The next open note measures as it did before. A/B 12 s, bars 13 to 16.

### Ta7cee919 The bass spoils the passing diminished chord: it approaches from above, or from a fifth the chord does not have

- Where: `swing/engine.cc:847-850`; defect, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: The A part's changes Eb6, E dim, Fm7 exist for the bass line Eb, E, F rising by half steps. The approach-note rule ignores this. On beat 4 of bar 1 it plays the half step above E with probability 0.40, which is already F, the line's goal. With probability 0.25 it plays B natural, a perfect fifth above E, which is in neither E dim (E G Bb Db) nor Eb6.
- Consequence: The best-known bass motion in these changes, climbing D flat, D, E flat, is heard as a step past the goal and back in most A parts. The diminished chord then sounds like a detour. When the perfect fifth falls, the listener hears a wrong note against the reeds' long note.
- Suggested: When after.quality == kDim, always use the half step below (11), which here is the tonic itself. When c.quality == kDim and the next root is a half step higher, use 11 as well, so that beat 4 of bar 2 leads up to F. Still draw walk_.unit(), so the rest of the line stays the same.
- Done when: In a rendered score, beat 4 before every D dim (sounding) is Db, and beat 4 before the following Ebm7 is D, in all A parts. A/B of bars 1 to 4 (about 10 s at 92).

### T7fdfdf2d Second A: the third brass answer strikes together with the tune's cadence note instead of answering it

- Where: `swing/brass.h:70-70`; defect, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: The answer at beats 23 and 23.5 starts on exactly the same beat as the tune's own quarter note at 23. It is not in one of the tune's long notes, as the rule in the header says, and it covers the end of the phrase it should be replying to.
- Consequence: At the turn home the tune's falling C is topped by a trumpet Eb a third above it, so the listener hears a brief change of voicing or a blurred cadence, not a reply. It also crowds the real last answer, which begins only two beats later at 25.5, so that arrives without space before it.
- Suggested: Delete the two notes at 23 and 23.5. Let the last answer open with the same rhythm and place in the bar as bar 4's (beats 2 and and-of-2): {25, 0.5, 75, -1}, {25.5, 0.5, 79, 1}, then the landing {26.5, 1.25, 77, 2}. Bars 4 and 7 then share one figure, and the silence through bars 5 and 6 sets it up.
- Done when: In the played score of the second A no brass onset coincides with a reed onset (within 0.05 s), and brass onsets in bars 4 and 7 start on the same beats of the bar. A/B bars 12-15 of the chorus (about 10 s): the tune's cadence is heard alone, then the brass replies.

### Tf14fdced The clarinet alone is played with the section's manners: it never scoops or bends, though its model can go 200 cents

- Where: `swing/engine.cc:590-592`; improvement, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: A solo clarinet line (kFloat) goes through the same reed() as the whole section. It gets the section's timing and no pitch inflection at all, while the trumpet, whistler and singers have solo manners of their own. pajupilli's clarinet offers a lip bend that the page never asks for.
- Consequence: The blackbird, the ballads' floating line, 'A question, answered' and 'Clarinet's good night' sound like one voice of the section with the others muted. In a real solo the blue third would be a plain fretted semitone, and the player would be the least personal of the page's soloists.
- Suggested: When the clarinet is alone (kFloat, later the solo), reuse the whistler's rule. Into a note longer than one beat that starts off the beat or begins a phrase, start 60 to 70 cents under and come up in about 80 ms: setLipRoll(-0.33) at the note, released through a leaky integrator in block(). For the blue third, start the G about 100 cents low and take 150 to 250 ms to reach it, at most once in eight bars. Give this line the horn's own lateness in place of the section's kLate, with short eighth runs left on the beat. Section notes keep roll 0.
- Done when: Render the clarinet alone in the bird scene's opening (written bar 'fly up' 80 84 87) and in 'A question, answered'. A pitch track shows 50 to 80 cents under at the start of the marked long notes, within 10 cents after 0.15 s, no register jump, and unchanged section notes. A/B 10 s of 'A question, answered': which clarinet is a person asking?

### T0b7da654 The place 'Old record' never sounds like a record: the needle is a trap in the hall while the band stays at the page's normal sound

- Where: `swing/scenes.h:637-640`; improvement, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: In the 'Old record' opening, return and glimpse only a needle noise is added. The band's bandwidth, distortion and noise do not change, although the engine has a record stage that could do it and that follows its setting without a step.
- Consequence: The joke is told by the notes only. The listener hears a live band in a hall playing a repeating figure with some scratching by the drums, and when the fist hits the table nothing opens up. The best moment of this scene, the small gramophone turning into the real band, is missing. The owner has asked for more of these scenes.
- Suggested: In tell(), when a kNeedle starts, set a record target of 1.5; when kThump sounds or the needle's length is over, go back to gParam[kRecord]. finish() passes that target instead of the setting. Record's own formulas at 1.5 give about 220 Hz to 2.9 kHz, a small wind-up gramophone, with noise and drive half as much again; only `mono` must be held at 1. Widen the 0.05 s integrator to about 0.3 s for the opening-up, so that it blooms and does not jump. Every engine copy handles the trap events, so the copy that runs finish() knows the moment.
- Done when: Render scene=26 energy=0.5 for 20 s. In the opening's stuck figure the band's spectrum should be over 12 dB down at 5 kHz against the first bar of the chorus, and be back within about 1 s of the thump. A/B with the present version: is it now funnier when the table is hit?

### Ta72ef71b The shout's top note (concert B flat 5) is a plain 0.8 s note: no shake, almost no vibrato, though the horn model has a shake tuned for that very pitch

- Where: `swing/engine.cc:558-569`; improvement, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: The highest and loudest brass note of the chorus, beat 26.5 of the last A (written 84, sounding B flat 5), gets no ornament and only about a fifth of the usual vibrato depth, starting after 0.3 s. HornPlayer::setShake exists, is reachable through Player::horn, and is never called from swing/.
- Consequence: Eleven stabs climb to this note and then it just sits there while its level tapers by 8 dB. It is the one moment in the chorus where a dancer would look up at the trumpets, and the lead has nothing to do on it. The peak reads as one more chord.
- Suggested: Add a shake flag to Shape, set only for trumpet 1 on the non-stab note of the last A when the reeds lead and the sounding length is at least 0.6 s. In render or phrase, move horn->setShake towards 0.35 from 0.15 s after the onset through a leaky integrator of 0.06 s, and back to 0 at the note's end. Give that player taper 2 instead of 8 on this note, and raise him 2 to 3 dB while it shakes. Scale the amount with humour, for example 0 when isSerious. The other five hold straight. At tempos where the note is too short, leave it plain.
- Done when: Render trumpet 1 alone at 92, 95 to 97 s. The pitch track alternates between B flat 5 and a note 3 to 5 semitones above it, at least three times, and settles at the end. Then A/B 87 to 98 s of the full band. The other shout notes are unchanged.

### T4cea50a4 The bass circles the same ten semitones all chorus: no climb into the bridge or under the last A's shout

- Where: `swing/engine.cc:823-850`; improvement, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: Every walked note is the nearest key to the last one, with a constant pull to key 37 (Db2). The line has no register that depends on the part, and no target further away than the next root.
- Consequence: The melody, brass and drums all grow toward bar 30 while the bass marks time in the middle. The listener misses the long rising or falling line that tells the ear a new part is coming, and the bridge sounds in the same bass register as the A's.
- Suggested: Replace the constant 37 by a centre that moves with the bar of the chorus: 36 in the first A, 38 in the second, 41 in the bridge falling to 34 over its last two bars, then in the last A from 34 rising evenly to 44 by its seventh bar. Raise the pull from 0.15 to about 0.4 so that it wins over nearness, and the upper limit from 47 to 50. Move the centre a little each beat so the line goes there by step, not in one leap.
- Done when: From the played score, take the mean bass key of each two bars. In the last A it rises by at least 5 semitones from bars 1-2 to bars 6-7, and the bridge's first four bars lie at least 2 above the first A's mean. No leap over an octave. A/B the last A (78 to 99 s).

### T46d2f3a3 The last A's brass never states a riff: its two-bar figure is displaced on the repeat, then dropped

- Where: `swing/brass.h:72-79`; improvement, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: kShout sets up a two-bar figure in bars 1-2 but answers it in bars 3-4 with the second half moved 1.5 beats earlier, then changes to another rhythm in bars 5-6. No brass figure in the shout is heard three times in the same place in the bar, so nothing builds by repetition.
- Consequence: At the climax (about 80 to 96 s in PlayedScore-1) the listener hears scattered punctuation. There is no figure to recognise the second time and wait for the third time, so the shout gets louder without gaining tension.
- Suggested: Say one two-bar figure three times, then break it. Keep {2.5} and {6.5, 7}. Keep {10.5} and move 13/13.5 to {14.5, 0.5, 80, 3}, {15, 0.5, 82, 6}, which strikes with the reeds' own two eighth-place notes there. Replace 17.5/19.5/21.5/23.5 with {18.5, 0.5, 79, 5}, {22.5, 0.5, 80, 4}, {23, 0.5, 82, 6}. Keep the bar 7 tag (25.5, 26, 26.5) as the break. All leads are chord notes already used over the same chords.
- Done when: In a new played score of the last A at 92, the brass onsets in bars 1-2, 3-4 and 5-6 fall on the same beats (2.5 | 2.5, 3), and bar 7 differs. A/B the last A's first 7 bars (about 18 s), old against new: can a listener clap the brass figure by its third time? brass_test still reports 0 wrong.

### T43bd22aa The pushed off-beat notes are sung 'wah', whose vowel opens only about when the next beat arrives, so the anticipation is blunted

- Where: `swing/voices.h:125-128`; defect, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: Every note longer than a beat is sung kWah, including the tune's syncopations on 2.5 and 10.5. Its vowel moves from near 'u' to 'ah' on a fixed 0.22 s ramp plus smoothing, so it is only half open roughly 0.2 s after the onset. At 92 a minute the next beat comes 0.235 s after the off-beat. At 124 it comes 0.19 s after.
- Consequence: Where the reeds hit the 'and' of two, the singers slide in on a dark vowel and the bright 'ah' blooms about on beat three. The ear takes the bloom for the accent, so the push that swings the tune turns into a slow yawn on the beat. The faster the song, the later it is.
- Suggested: For off-beat notes longer than a beat, sing kBah, giving 'doo-BAH' with its closure before the note. Or make the opening time part of Sung: 0.05 s when the note is off the beat, and min(0.22 s, 0.25 of the length) otherwise, with a short lip rounding at the start. Keep the slow wah for long notes on the beat and for the calls' last chords.
- Done when: In the lead soloed, bar 1 at 92 and at 124, track F1 of the note on 2.5. It should pass half of its travel within 80 ms of the onset. A/B bars 1 to 4: the accent is heard on the 'and' of two, together with the reeds' version of the same bar.

### Ta7d17ce6 The tune never strikes beat two, so the claves' two-side is contradicted in every bar of the rumba

- Where: `swing/tune.h:17-34`; improvement, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: The melody's rhythm is the foxtrot's in every dance, almost always dotted quarter plus eighth in each bar. The rumba's claves alternate a three-side (beats 0, 1.5, 3) and a two-side (1, 2). No note of the whole chorus begins on beat 1 (counted from 0), so the first stroke of the two-side is never met by the tune.
- Consequence: The claves sound laid over a foxtrot, not as the frame the tune hangs on. A rumba dancer, whose quick-quick-slow begins on the second beat (dances.h:43), gets no help from the melody on that step anywhere in 32 bars.
- Suggested: In rumba and cha-cha-cha re-time only the A part's 0-based bars 1 and 5, keeping pitches and chords. Bar 1: {4,1,76},{5,1,79},{6,1.75,82}. Bar 5: {20,1,77},{21,1,80},{22,1,79},{23,1,74}. These bars then strike 1 and 2 with the claves, while bars 0 and 4 keep 0 and 1.5: a 3-2 tune. For tango the same place can move the last note of bar 1 from 6 to 7 ({4,1.5,76},{5.5,1.5,79},{7,.75,82}), so that the tune lands on the bass's 3-3-2. Do it as a small per-dance replacement in chorus(), chosen again when the dance changes. It needs the pattern tied to the tune's bars to be right every time.
- Done when: Count the A part's onsets on clave strokes: 3-2 must beat 2-3 clearly (from 11:11 today to 13:11 with the two bars changed), and both changed bars must have onsets on beats 1 and 2. A/B of bars 1 to 8 of the rumba (about 19 s at 102 quarters a minute): does the second bar of each phrase sit with the claves?

### Tc1658420 Nobody in the band ever shouts: the telephone's "hello?" is five saxophones while four men stand idle

- Where: `swing/scenes.h:134-139`; gap, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: The place promises that someone answers the telephone, but the answer is always the reeds' unison riff, whoever leads. The quartet can only take a kCall when the singers have the next chorus, and in passages it has just 'ooh' and 'wah', never the open, hard 'bah' that its model already has. A band shouting an answer, a stock laugh of the time, is absent from all 27 places.
- Consequence: The clearest question-and-answer joke on the page loses its human being: the phone rings, the reeds ring, and the reeds also pick up. With the default 'In turn', the opening is led by the reeds, so a listener who picks the telephone never hears a person answer before the singers' own chorus, and even there the hello is the saxophones'.
- Suggested: Add one Who, kShout: the four men, whoever leads, through the existing quartet() with kBah for the short note and kWah for the long one, weight about +4. In the telephone opening and returns replace the two hel-lo riffs: `{4.5, .5, 70}, {5, 1, 79}` over C 7, and at the end `{12, .5, 74}, {12.5, .75, 80}` over B flat 7, rising like a question. At stage 2 leave the first one out: it rings and nobody answers. If it pleases, give the café its order (`{8, .5, 80} .. {12.5, .75, 77}`) the same way.
- Done when: scenes_test's quartet range check, extended to kShout, stays clean. Render the telephone opening at energy 0.34, humour 0.5, reeds leading: the four voices' keys sound at beats 4.5 and 5 of the last four bars and the reeds are silent there. A/B the opening's last 4 bars plus 2 bars of the tune, about 16 s: can a listener who was not told say that somebody answered the phone?

### Ted503d28 Passing eighths on the ninth leave three inner voices standing still, where the clarinet-led style moves all five

- Where: `swing/reeds.h:47-50`; improvement, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: closeUnder treats every melody ninth as a chord tone, even a short unaccented eighth passing by step to the root. The three inner notes are then the same under both melody notes, so only the clarinet and the doubling tenor move. The rule's own passing-diminished chord would move every voice, but it is never used here.
- Consequence: Even once the dropped notes are repaired, the most characteristic figure of the tune sounds like a clarinet and tenor moving over a stuck chord, with the altos tonguing the same note again. The rich shimmer of five voices sliding together, by which a listener knows this style, is missing from the first bar.
- Suggested: Give voiced()/closeUnder a `passing` flag, set in Band::reeds (and perform's calls) when the note is at most 0.5 beat long, is not the first of its phrase, is the chord's ninth, and goes on by step (1 or 2 semitones) to the next note over the same chord. With the flag set, return {lead, lead-3, lead-6, lead-9}. Long and accented ninths, such as Bb4 over Ab7 in bar 4, stay as they are.
- Done when: `reeds_test show`: in bars 1 and 3 of each A, no inner seat has the same key on the passing eighth and on the note after it. A/B by ear: bars 1 to 4 alone with front=0, about 11 s, with the note-off fault repaired in both versions.

### Tdc2715e5 The melody is late by the same constant on and off the beat, and above about 154 a minute the reeds play ahead of it

- Where: `swing/engine.cc:805-807`; improvement, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: The lay-back is one number added to every note, downbeat or off-beat. The measured pattern of swing soloists is late downbeats with off-beats together with the cymbal. The number also changes sign: it is negative above energy 0.79, so the tune then precedes the beat.
- Consequence: A constant shift is heard as a part slightly behind, not as relaxed against a tight cymbal. The off-beat pushes, the tune's heaviest notes (phrasing.h:49), miss the hi-hat and in the last A come 12 ms after the brass that shares them, since blow() has no kLate. At fast tempi the tune sounds hurried rather than easy on top.
- Suggested: Make the delay depend on the place in the beat. Reeds, on-beat notes: about 0.020 s up to 150 a minute, falling linearly to 0.008 s at 200 and never negative. Off-beat notes (`off`): 0 plus the drummer's lean. Whistler, mezzo and quartet lead in say(): 0.030 s on the beat, 0 to 0.005 s off it. Let the kLate knob set the on-beat amount. Move a joined note's end with the next note's onset, so that slurs still overlap by 12 ms.
- Done when: From the events' times before `speaks` is subtracted, over one chorus: the lead reed's median delay to the grid is 15-25 ms on beats and within 6 ms off them at 92 and at 156; no median on-beat value is negative at 197. A/B 15 s of the first A at 92 and at 156, and of the whistler's first eight: which lies back while the pushes still lock with the hi-hat?

### T8afa2a75 A ballad's hi-hat is two dry closed stick ticks a bar; the instrument's brush and half-open ring are never asked for, so nothing sustains the slow time

- Where: `swing/engine.cc:866-873`; gap, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: In a ballad the hi-hat plays only key 42 (closed, stick) on 2 and 4. The open stroke on 1 and 3 and all skip notes are switched off. The hi-hat model has brushed strokes (43 closed, 47 open), but no file in swing/ uses them.
- Consequence: At 60 to 78 a minute the time is dotted out, not carried. Close-hold dancers move through the space between the beats, and there they hear nothing leading into 2 and 4. The medium songs have a 'tsss-t' that breathes from 1 into 2; the slow ones, which need it most, have a metronome's tick.
- Suggested: In a ballad play 47 (brushed, open) on 1 and 3 at about velocity 34 with footNext about 0.25, and 43 (brushed, closed) on 2 and 4 at about velocity 44. The open stroke then rings softly for one beat and is closed on 2 and 4. Extend the `e.key == 46` test in tell() (line 950) to 47, with the lower height. No skip note is needed.
- Done when: Solo the hi-hat at energy 0.1: energy above 2 kHz lasts from beat 1 to beat 2 and from 3 to 4, and falls at 2 and 4. In the full band its level is no more than about 2 dB over the present ticks. A/B the first 4 bars of the tune (about 14 s): the time is heard as continuous and no stroke stands out.

### T9b0fb045 The train's farewell whistle sounds the very notes of the last chord while the chord is still held, so the final joke melts into it

- Where: `swing/endings.h:43-43`; defect, priority 0.25, severity 2.3, confirmed, 1 reviewer(s)
- Claim: For the Train ride, the page's default place, the one far-off whistle at the end starts 1.4 beats into the last bar and is over before or about when the held last chord is released. Its four pitches are four chord tones the reeds are holding, in the same octave.
- Consequence: The listener who chose the train and waits for its goodbye hears a slightly thicker last chord, not a whistle over the hills. The place's last word is lost on the page's default song. With a serious song it is about 5 dB softer still.
- Suggested: For kTrainRide only, start the whistle when the chord lets go: beat 3.6 of the last bar in place of 1.4, and 1.0 s long in place of 1.4 s, so that it ends inside the 1.5 s of silence the engine keeps before the song is over (engine.cc line 487). Leave its level and distance as they are.
- Done when: Render the Train ride with ending 1 and listen to the last 8 s: a far whistle must be heard alone, after the reeds have stopped. By meter: run traps_heard.py's comparison (solo seat against muted seat) on the ending. The whistle should be over the band in its best third-octave, not under -4 dB.

### T5e6ec334 All 22 seats stand on one line 6.5 m from the microphone: no singer steps up to it, no brass or drums sit behind

- Where: `swing/engine.cc:283-285`; gap, priority 0.24, severity 3.0, confirmed, 1 reviewer(s)
- Claim: The seats have only a left-right place. The comment says the rhythm section is behind the reeds, but nothing gives it, the brass or the singers any depth, so the direct-to-room ratio is the same for everyone and the balance is made by gains alone.
- Consequence: In a one-microphone recording depth is the mix: the vocalist or soloist is close and dry, the saxophones a few metres off, brass and drums at the back with more room on them. Here a soloist is a level raised in a distant group. A listener hears a modern fader balance behind a filter, and the mezzo and whistler never come forward out of the band.
- Suggested: Use Room::moveSource, which exists and works for sources without parts (everyone but the reeds, who stay as the reference row). Call it once per seat when it first returns true, with y towards the listener. As a start: whistler, mezzo and lead singer +3.0 m, the other three men +2.5, guitar -0.5, bass -1.0, brass -1.5, hi-hat and bass drum -2.0 (the stage is 3 m deep). Then lower the mouths' kBalance so their loudness is as before: by my estimate about 2.5 dB at +3 m. The change is then one of nearness, not of level.
- Done when: Render the mezzo and the bass drum each alone with record=1 and compare the energy of the direct arrival with the rest: equal shares now, the mezzo's at least 5 dB more direct than the drum's after. A/B 20 s of the singers' chorus, loudness matched: she should sound in front of the band without being louder.

### T9412e36b The bridge's trombones are a static pad: one tongued chord a bar, the same three notes for two bars, no swell inside a note

- Where: `swing/engine.cc:535-540`; improvement, priority 0.24, severity 3.0, confirmed, 1 reviewer(s)
- Claim: In the only eight bars where the trombones have a part of their own, they strike one chord a bar, let it decay, leave a gap and strike again. In bars 5 and 6 they repeat the identical voicing. Every note gets lighter and none grows.
- Consequence: Eight bars of organ-like background 5 to 9 dB under the reeds. A listener hears harmony being filled in, not a trombone section crooning. The owner asked for the brass to phrase as the reeds do (every note with a weight, notes joined as syllables), and this passage does not.
- Suggested: Three small changes.
1. Join the voices. Where a trombonist keeps his key into the next bar, tie the note instead of retonguing it. Where he moves by one or two semitones, overlap the keys by 12 ms with kCueJoin = 1, so the player's own legato tongue is heard. Breathe only after bars 4 and 8.
2. Move bar 6. At its beat 3 go up one inversion of the same Eb7: Db4 Bb3 G3 becomes Eb4 Db4 Bb3, all chord notes and no more than three semitones each, then fall to Db4 Bb3 Gb3 in bar 7.
3. Swell. In bars 2, 4 and 7-8 let the notes grow, using a negative taper as hold() already does and a slow setBreath of about +0.1 for the trombones, which HornPlayer reads as dynamics. The tone then brightens as it grows.
Give trombone 2 about 2 dB more in bars 1 to 3, so the descending half steps are heard.
- Done when: The played score shows no identical three-note chord struck twice in a row in the bridge, and no gap between trombone notes except after bars 4 and 8. The trombone stem's level rises at least 3 dB within bars 7-8, with its spectral centroid rising too. A/B of 57 to 79 s at the page's opening settings.

### T8d214f34 The whole performance stays in D flat: four-bar interludes between choruses, and none of them modulates

- Where: `swing/tune.h:12-12`; gap, priority 0.19, severity 2.7, confirmed, 1 reviewer(s)
- Claim: The key is one compile-time constant used by the tune, the brass, the openings, the returns and the endings. Every return is I-VI-ii-V in the same key and leads back to the same first note. No chorus is ever in another key.
- Consequence: The returns are where a chart would lift the band into the singer's key. Here they set up a change of soloist and land where they left. After three or four rounds of the same 32 bars in the same key, the ear stops noticing the entries. Dance-band vocal choruses were commonly put in the singer's own key by a short modulating interlude, so this is period practice as well as my taste.
- Suggested: Give each chorus a shift in semitones: 0 for the reeds and the whistler, +2 (sounding E flat, the key it is written in) for the singers, back to 0 for the reeds. Add the shift in chordAt, chorus notes, Passage and brass. In the return before the singers, keep bars 1-2 in the old key and put bars 3-4 in the new one (F minor 7, B flat 7 sounding), with the pickup already in the new key. At +2 the lead singer's tune spans MIDI 60 to 71 instead of 58 to 69, under the quartet's cap of 75 for its top voice. No trumpets play in that chorus, so their limit of 82 is untouched. An ending takes the shift of the chorus it follows.
- Done when: In a played score of return 2 and the singers' first A, the last bar of the return has a B flat 7 and the singers' first tune note is G4 (67), not F4 (65). If the song ends after that chorus, its last chord is E flat. Listen from the last 5 s of the whistler's chorus to 10 s into the singers', with and without the shift.

### T9aa25027 The ballroom is empty: nobody claps after a solo chorus or after the last chord

- Where: `swing/engine.cc:484-490`; gap, priority 0.19, severity 2.7, confirmed, 1 reviewer(s)
- Claim: No audience reaction exists anywhere in the page. No trap is applause, and the song is declared over 1.5 s after the ending's last bar, so there is not even time for one. The only people are street walkers (kCrowd), cafe talkers (kTalk) and a station loudspeaker (kAnnouncer), each tied to its own place.
- Consequence: A listener who sets the record knob towards 'The ballroom' hears 5200 m^3 of reverberation with no one in it. The whistler or singers finish 32 bars and nobody notices; the last chord dies and the sound just stops. On a late-night remote, the hall's applause is what tells the listener that there is a room, that people were dancing, and that the number is over.
- Suggested: Add one trap, kApplause, reusing crowd()'s loop: about 40 clappers instead of 14 walkers, 3 to 5 claps a second each, short modes around 900 to 2500 Hz with 3 to 8 ms decay, and a pressure that rises in 0.4 s and falls over 2 to 3 s as clappers drop out. Use it in two spots. (1) After the ending: start it about 1 s after the last chord has gone, near 0.3, for 4 s, and move kOver from 1.5 s to about 6 s. The calm arrival and a moment of silence stay as the owner settled them. (2) In the first two bars of the return after a whistler's or singers' chorus, about 10 dB under the reeds. Leave it out for serious ballads in the second spot, and scale it by realOf(humour) as other sounds are.
- Done when: Render the end of a song with record 0.2, from 5 s before the last chord to 8 s after, with and without applause, and compare by ear: the last chord must be fully heard before the first clap. Render 5 s before to 10 s after the end of the whistler's chorus: the reeds' riff stays at least 8 dB (A-weighted) over the applause.

### Ta0b091aa The evening stops after every song: no next number, and no song ends by itself

- Where: `swing/page.html:242-249`; gap, priority 0.19, severity 2.7, confirmed, 1 reviewer(s)
- Claim: A song never ends unless the listener presses 'End the song', and when it ends the page goes to Stop. Nothing leads from one number to the next, so a set of different places, speeds and dances can only be heard by operating the page between songs.
- Consequence: The listener either hears one song circle for as long as the page is open, with the place's story starting over after its third chorus, or gets silence and a button. The spell of a band playing through the evening, where a fast number follows a ballad and one wonders what comes next, is never felt. This comes before other known simplifications because it displays the 27 places, 6 dances and 20 endings the page already has.
- Suggested: Add one toggle, 'Play on through the evening', in page.html only. (a) Count the returns (d.bar entering 64 to 95 from the chorus). At the third, where the places' stories reach their climax, send `end: true`; the engine then ends after the next first A. (b) At bar 128, instead of `play: false`, wait about 3 s, choose the next song and send its settings, then `from: -1`. Choose a place not heard in the last five, energy at least 0.25 away from the last, and a dance other than swing about one time in four. Update the visible sliders so the listener sees what was chosen. With the toggle off everything stays as it is.
- Done when: With the toggle on, leave the page alone for 15 minutes. At least two songs end by themselves and each next opening begins 2 to 6 s after the last one is over, with a different place and an energy at least 0.25 apart. Listen to 20 s across one join: a calm end, a silence, a new place.

### T398ea564 Behind the whistler the reeds only hold chords; the place's riff from the opening never goes on under the tune

- Where: `swing/engine.cc:665-690`; gap, priority 0.19, severity 2.7, confirmed, 1 reviewer(s)
- Claim: When someone else has the tune, the reeds' only accompaniment is pads(): soft sustained chords of one or two to a bar. No code path plays a riff behind a soloist, although every non-ballad place except chaos and own tempos has material for one and the project's own plan asked for it.
- Consequence: In the whistled chorus at 92 (about 84 s) the reeds behind the solo have no rhythm of their own through both opening As. The band waits politely where a riff band would set a figure and push the soloist. The train rhythm that opened the song is heard again only in the four-bar returns.
- Suggested: In the second A of the whistled chorus, bars 1-6, replace the pads with the place's riff, starting with the train. Its cells already fit the tune's chords: written 67, 67, 70 over E flat 6 (bar 1) and over E dim (bar 2), 68, 68, 72 over F minor 7 (bar 3). Over B flat 7 (bar 4) use 68, 68, 70. Use 67, 67, 70 in bar 5 and 68, 68, 72 in bar 6. Rhythm: eighth, eighth, quarter, twice a bar. Play it as a kRiff line through the existing reed() path, starting near the pads' -9 dB so the soloist stays on top. Keep the pads in the first A, so the riff arrives as an event, and keep bars 7-8 free for the trombones' tag and the glimpse.
- Done when: Render the whistled chorus (front = whistled). A new played score shows alto, tenor and baritone attacks on 1, and of 1, 2, 3, and of 3, 4 in bars 9-14 of the chorus. The whistler's A-weighted level is still at least as far over the reeds as agreed for a soloist. A/B bars 9-14 (about 16 s): riff against pads.

### Tc5f95943 The guitar's chunk changes length with the chord: on A-string grips every voice is choked after 30 ms, on low-E grips one voice rings on

- Where: `swing/engine.cc:857-864`; defect, priority 0.19, severity 3.3, uncertain, 1 reviewer(s)
- Claim: The page always asks for root, seventh/sixth and third. For Db6, D dim, Ebm7 and Eb7 the player takes this on strings 5-3-2, with the D string dead. Its four-to-the-bar touch damps every string except the D string 30 ms after the stroke. So on those chords all three notes are killed at once, while on Ab7, Bb7, Bbm7, Gb6 and Fm7 (strings 6-4-3) the D-string voice sounds for the written 0.27 to 0.36 s.
- Consequence: For the first three bars of every A the guitar is a pitchless tick. In bar 4 (Ab7) a clear tenor note suddenly appears, and from bar 5 this alternates every two beats. The pulse has no steady body, and the harmony is missing exactly on the home chord. The ending 'Three small chords' (endings.h:162), where the guitar is alone, is on Db6: three ticks. In a ballad (length x1.4, over 0.6 beat) the touch is off, so it is not affected there.
- Suggested: Ask only for grips on strings 6-4-3, so the player's singing D-string voice is always there. Put a guide tone (third, or sixth/seventh) at MIDI 51 to 57 on the D string, the other guide tone at 56 to 62 on the G string, and the chord tone nearest that fret at 41 to 50 on the low E. Examples: Db6 = 44 53 58 (frets 4 3 3), D dim = 44 53 59, Ebm7 = 46 54 61, Ab7 = 44 54 60 (as now), Bb7 = 46 56 62 (as now).
- Done when: Render the guitar solo (render.cc solo 7) for bars 1-8 of the first A at 92 a minute with PJ_JAZZ_DEBUG=1. Every 'four to the bar' line should show a note on s4. Measure each chord's time to fall 20 dB: beats of the same kind (1/3, 2/4) should agree within about 30 % between Db6 and Ab7, whereas now they should differ by several times. A/B the first 12 s of the tune.

### T0dcfaa2e 'End the song' can stop the dance after a quiet first A: there is no last eight to go out on

- Where: `swing/engine.cc:467-470`; improvement, priority 0.18, severity 2.4, confirmed, 2 reviewer(s)
- Claim: The ending replaces the last bar of whichever A part comes next: bar 8, 16 or 32. Asked for early in a chorus, the song goes from the first A, where the brass rests, straight into a soft ending, so its last chorus has no peak at all.
- Consequence: The dancers get no notice and no last fling: eight easy bars, then a slow-down. After a shout, the calm ending would be a release. After a first A it sounds as if the band gave up.
- Suggested: When ends_ is set in swing outside ballads, go to the last A next: at the end of the eight now playing (bars 8, 16, 24), set bar_ = 24 with the reeds in front, play the shout, and put the ending at bar 32 only. Every A begins with the same pickup and chord, so the jump is seamless after bars 8 and 24; after bar 16 the pickup is the same too. Cost: at most 8 bars more than now when asked during an A (21 s at 92, 13 s at 150). Change the button's text to 'One more eight, then home'. Ballads and the other dances keep today's rule.
- Done when: Render with sw_end asked in bar 3 at energy 0.6. The played score should show bars 1-8, then 25-31 with trumpets, then the ending. A/B listening: from bar 5 to the last chord, old against new (about 25 s of the new one from the last A on).

### Tc2b2ee07 The singers' 70-cent scoop is written for the pushed notes but can never sound in the chorus

- Where: `swing/voices.h:41-44`; defect, priority 0.18, severity 2.0, confirmed, 1 reviewer(s)
- Claim: say() asks for a 70-cent scoop only on off-beat notes longer than a beat. begin() applies it only when the breath was not sounding. In the chorus every such note follows an eighth held at its full length, so the breath is always sounding and the scoop is always discarded.
- Consequence: Mezzo and lead land cleanly on every long note, so the expressive lean the author intended on the heaviest notes is missing. The vocal chorus sounds more like an instrument than a singer.
- Suggested: In begin(), when joined and s.scoop > 0, set `under_ += s.scoop` and let it decay as now (0.05 s, or 0.08 s for a slower lean). At the changeover, use a target that starts from the old pitch, so that no step is heard. Give it to the mezzo at 70 cents and to the lead at about 40 cents. Use it on perhaps two of three pushes, so that it does not become a tic.
- Done when: Pitch track of the mezzo in bars 5 to 8 (the push is on 10.5 of that eight): the long note is 40 to 70 cents under its key about 30 to 60 ms after the glide begins and within 10 cents by 200 ms, with no jump between blocks. A/B the same bars.

### Tee44c841 The record does not turn: its noise is steady and its ticks random, with nothing at the 0.77 s of a 78's revolution and no wow

- Where: `swing/engine.cc:235-240`; gap, priority 0.18, severity 2.0, confirmed, 1 reviewer(s)
- Claim: The Record stage has stationary pink noise and Poisson ticks. It has no component periodic with the turntable, neither a swish or a repeating tick in the noise nor any slow pitch movement of the music.
- Consequence: Random ticks over an even hiss are heard as a noise layer laid on top. On a shellac disc a scratch comes round every 0.77 s and the surface breathes with it. That slow cycle, drifting against the band's beat (0.65 s at 92 a minute), tells the ear that a disc is turning. The default page sound is 80 % of the way to the record, so this is heard nearly all the time.
- Suggested: Add a turn phase at 78/60 Hz to Record. Multiply the hiss by 1 + 0.25 sin(2 pi turn). Keep one or two soft scratches at fixed phases, about 6 dB under the loudest random ticks, each lasting 10 to 20 turns and fading in and out over a few turns so that none becomes a metronome. Bring the random ticks down to about 3 a second. As a second step, a delay line of a few ms modulated once a turn for a wow of about 0.1 % peak (0.12 ms of delay either way), scaled by `amount`; try it separately, since held reed chords with vibrato may hide it.
- Done when: Render 30 s with record=1 and start=30, so the disc turns without the band. The autocorrelation of the noise's envelope should have a clear peak at 0.769 s, where there is none now. A/B 20 s of the same passage with the band: the surface should be recognised as a disc, and no tick should be mistaken for the hi-hat.

### Tb11b8088 The fills are three versions of the same few snare taps, all ending on 4-and; the roll the table already has is never played in swing

- Where: `swing/brass.h:100-106`; improvement, priority 0.18, severity 2.0, confirmed, 1 reviewer(s)
- Claim: All fills in every chorus are two or three single snare strokes on swung eighths in beats 3 and 4, every one with its loudest stroke at 3.5. The snare's growing roll exists in traps.h but only the tango uses it.
- Consequence: There are four fills a chorus, and by the second chorus they are predictable. Going into the shout, where a press roll would pull the whole band over the bar line, there are the same taps as before the bridge, only louder.
- Suggested: Give Hit a length (0 for a tap). In bar 23 (counted from 0), before the last A, play a press roll from beat 2 to beat 4 at about 0.5 to 0.6 of the taps' level, growing as the model already does, released by the hat and kick on the next beat 1. In rhythm() pass time(h.at + len) - time(h.at) as the Sound's len. In bars 7 and 15 let one of the choices leave 3.5 empty, for example taps at 2 and 3 only, so that the pickup is alone, and never play the same choice twice in a row.
- Done when: List the fills of three choruses: no two in a row are alike, at least one does not end on 3.5, and bar 23 has a snare event of two beats (1.3 s at 92 a minute). A/B bars 22 to 25 (about 10 s): the roll is heard under the reeds' pickup, grows without steps, and stays under the tune by the A-weighted meter.

### Te33d6c88 The late tenor plays the same note, length and loudness in every place and at every return

- Where: `swing/scenes.h:705-709`; improvement, priority 0.18, severity 2.0, confirmed, 1 reviewer(s)
- Claim: The band's own running gag never develops: at a joking setting every opening and every return outside a ballad, in 25 of the 27 places (all but chaos and own tempos), ends with tenor 2 on the same key, 0.4 beat long, +2 dB. The places' tag sounds beside it (`if (isJoking(...)) add(..., stop, ...)`) do not look at the stage either.
- Consequence: In a song of three choruses the listener hears the man who comes in late four times, in exactly the same way, and hears him again in the next place he chooses. A running gag lives on being changed: after the second time it sounds like a fault in the program, not like a character in the band.
- Suggested: Make it a small story by `stage`, with the same line type. Stage 0: as now. Stage 1: he comes in twice, `{13.25, .2, 74}, {13.5, .2, 74}`, having noticed the first. Stage 2: nobody plays, the hole stays empty (the audience waits for him). Stage 3: everyone but him comes in late together: a kCall stab at 13.25, length .4, key 74, no tenor solo. The place's tag sound then plays only at the stages where he is silent or alone, so that one joke is told at a time.
- Done when: Print the last bar of compose() for stages 0 to 3 at humour 0.8: four different outcomes, one of them silence. Listen to the four last bars, each with 2 bars of the tune after it, in a row (about 25 s) and compare with the present four.

### Tfad174fb The harmony is identical in every A of every chorus: no substitution or altered chord ever surprises

- Where: `swing/tune.h:43-48`; improvement, priority 0.18, severity 2.0, confirmed, 1 reviewer(s)
- Claim: chordAt() returns the same 16 chords for all three A parts, and for every chorus. The tune is never reharmonised, not even in the shouting last A, and no chord in the chorus's table is an altered dominant or a substitution.
- Consequence: By the last A the ear has heard this turn twice and knows every chord. Brass and drums get louder, but nothing in the harmony makes the listener look up. Ellington's arrangements often recolour a known melody with an unexpected chord (documented); putting it here is my taste.
- Suggested: In chordAt(), change one half bar of the last A only: at half == 57 (beats 114 to 116, bar 29, beats 3 and 4) return {6, kSeven} in place of the written C 7, before kKey is applied. That is the tritone substitute, G flat 7 leading by semitone into F minor 7. The melody fits as it stands: written G is its flat ninth and written E its seventh. closeUnder(79, {6, kSeven}) falls into its passing-note branch and gives 79 76 73 70, a rootless G flat 7 flat 9; closeUnder(76, ...) gives 76 73 70 66. Every section and the bass follow, because all of them read chordAt.
- Done when: reeds_test and brass_test still pass. The note log at bar 29, beats 3 and 4 shows the bass on sounding E and the second alto on B natural in place of B flat, while the first and second A are unchanged. A/B 12 s, bars 27 to 31.

### T3fe63fba No way to bring the tune or the place's sounds forward: every player is only on or off, though the engine takes levels up to 4

- Where: `swing/page.html:218-218`; improvement, priority 0.18, severity 2.0, confirmed, 1 reviewer(s)
- Claim: The page has no balance control except one slider for the brass. The engine accepts a level from 0 to 4 for each seat, smoothed, but the page only ever sends 0 or 1. A listener who cannot make out the melody or the traps can only silence players altogether.
- Consequence: A listener with little hearing above 4 kHz is left with only part of the high traps (cricket at 3.7 kHz, great tit at 3.2 to 4.2 kHz, maracas from 3 kHz) and less of the melody's edge over the band. He has to choose between muting the rhythm section, which kills the swing, and missing the tune or the joke.
- Suggested: Add two sliders to the existing knobs, both page-only, sent through the `level` message that exists. 'The band behind the tune': seats 6-9 and 16-21, from -9 to 0 dB, at first 0. 'The sounds of the place': seat 22, from -6 to +9 dB, at first 0. Multiply them into the 0/1 in `levels()`. In the dances seat 22 is also the hand percussion, and in swing the snare, so say so in the label.
- Done when: With both sliders at 0 dB the output is the same as before. With the band at -6 dB, the rhythm section and brass measure 6 dB lower and the reeds are unchanged. With the place at +6 dB, on Summer night, the cricket soloed in a 15 s passage rises by 6 dB. Both sliders are reached by Tab and moved by the arrow keys.

### T8d343e4b The guitar is left out of the agreement on who is ahead: in the last A it stays 3 ms behind the beat while bass and drums move early

- Where: `swing/engine.cc:862-862`; gap, priority 0.18, severity 2.0, confirmed, 1 reviewer(s)
- Claim: Bass and hi-hat strokes get bassLean_ and drumLean_, but the guitar gets a fixed +3 ms. So its distance from the bass grows to about 10 ms in the last A, more than the bass's distance from the drummer there (3 ms).
- Consequence: In the shout chorus, where the rhythm section is meant to push, the one player who strikes all four beats sits behind the other two and softens the front of the beat. The effect is small, but it is on every beat. That the guitar belongs with the bass and hat is general practice; how audible 10 ms is here is my estimate.
- Suggested: Add the mean of the two leans to the guitar's onset and release: `on + 0.5 * (bassLean_ + drumLean_) + 0.001 + 0.002 * feel_.sym()`. It then sits between bass and hi-hat in every part, through the same integrator, with no jump.
- Done when: Log the asked onsets in bars 25-31: the guitar's mean should lie between the bass's and the hi-hat's (now about 10 ms after the bass and 7 ms after the hat). A/B 12 s of the last A, rhythm section only, then the full band.

### T676e0450 Bar 17, beat 4: the reeds' passing diminished chord grinds in two minor ninths on the trombones' held chord

- Where: `swing/engine.cc:535-540`; defect, priority 0.18, severity 2.0, confirmed, 1 reviewer(s)
- Claim: In the bridge's first bar the trombones hold their chord for 3.6 beats, while on beat 4 the reeds harmonise the tune's lower neighbour as a full diminished chord. Two reed notes then stand a minor ninth above two trombone notes.
- Consequence: The trombones' first entry, meant to be the warm moment of the chorus, sours for about 0.4 s at 92 a minute, just before its most expressive chord change. It recurs in every bridge the reeds lead, and in the page's default setting that is two choruses of three.
- Suggested: In bar 17 only (eight == 2, bar == 0), end the trombones at beat 2.9 instead of 3.6. They breathe there and enter again on Abm6. The reeds' passing chord is then left alone with bass and guitar, and the new chord gets a fresh attack.
- Done when: In the played score, no trombone key overlaps the reeds' F5 D5 B4 Ab4 chord in bar 17. A/B of bars 17 to 20 (about 10 s), with the trombones raised 6 dB for checking.

### T59d3ce5c In the shout the first trumpet plays a whole tone over the tune at beat 17.5, the one shared push where the brass lead is not the melody

- Where: `swing/brass.h:77-77`; defect, priority 0.18, severity 2.0, confirmed, 1 reviewer(s)
- Claim: At bar 5, the 'and' of two, of the last A, reeds and brass strike together but with different top notes. The tune has written 77 and the brass lead has 79, a whole tone above it. The melody's step up is covered.
- Consequence: From the back of the hall the line written E flat, F, G is heard as E flat, G, G. The tune loses a step in the chorus's loudest part, and the two top lines rub a whole tone apart for that stroke.
- Suggested: Change the lead at 17.5 from 79 to 77. closeUnder already handles it as the chord's ninth (77 over E flat 6), as it does for the reeds. brass_test.cc's 'not a note of the chord' rule must then allow the ninth on a sixth chord.
- Done when: In a new played score of the last A, trumpet 1 and the clarinet have the same key at beat 17.5. A/B listening to bars 27-32 (about 15 s at 92 a minute): the tune's three-step climb in bar 29 can be sung back.

### Tf0f15910 The samba's sixteenths are a machine's: exactly even places with random jitter where a repeated lilt belongs

- Where: `swing/dances.h:28-33`; improvement, priority 0.18, severity 2.0, confirmed, 1 reviewer(s)
- Claim: The maracas, bass, guitar and cowbell of the samba stand on an exact quarter-beat grid, and the only deviation is random. Measured samba has a systematic one: the third and fourth sixteenths of the beat come early.
- Consequence: The maracas, which run all the time, sound like a sequencer. The samba bounces only by its accents and does not roll into the next beat, although the owner names the dance fusions among the best things here.
- Suggested: In dancing(), for kSamba only, move strokes at beat fraction .5 by -0.02 beat (-12 ms at 100) and those at .75 by -0.035 beat (-21 ms), for hands, bass and guitar alike. Leave .0 and .25 on the grid and the reeds' eighths straight. Keep the 3 ms of jitter on top.
- Done when: The median inter-onset times of the maracas at 100 a minute are about 150, 138, 141 and 171 ms, the same in every beat within 3 ms. A/B 12 s of the samba's first A, even against lilting.

### T67e6044f The first two bridges are the same music twice, and no brass player ever has the tune

- Where: `swing/engine.cc:657-662`; improvement, priority 0.16, severity 2.4, confirmed, 2 reviewer(s)
- Claim: In the whistler's chorus the bridge goes back to the reeds, over the same held trombones as in chorus 1, with the same notes and voicing. In a full round of 96 bars the reeds lead 40, the whistler 24, the singers 32 and the brass none.
- Consequence: The bridge is where a chart brings a new colour. Two choruses running, the listener gets the same eight bars from the same section, and six brass players are heard only as punctuation and padding. The sweet trombone solo, a trademark of the period (Tommy Dorsey's), is missing although the instrument is on the stand.
- Suggested: Give the bridge of the whistler's chorus to the first trombone alone, an octave under the written lead (`n.key - 12`). Sounding, that is MIDI 58 to 69 (B flat 3 to A4), inside the trombone's 41 to 70 'at ease'. Add a front value for it, returned at engine.cc:661, and play the notes through horn() with the seat as a parameter, slurred as bondOf has them, with late vibrato on the long notes. pads() then supplies the reeds' soft chords by itself, because the front is no longer kReedsLead, and brass() returns at `if (behind)`, so the held trombones make way. The soloist should sit at least 3 dB over the pads.
- Done when: The played score of chorus 2, bars 17-24, shows trombone 1 with every bridge note, the reeds only holding chords, and trombones 2 and 3 silent. A/B 20 s of the bridge as now against the trombone; the solo A-weighted at least 3 dB over the reeds.

### Tac41afd9 The trombones fall silent for the last 2.4 bars before the shout: no slide, no lift into the last A

- Where: `swing/engine.cc:535-540`; gap, priority 0.15, severity 2.3, confirmed, 1 reviewer(s)
- Claim: In bar 8 of the bridge the trombones play half a bar and stop. No brass sounds again until beat 2.5 of the last A. No trombone note anywhere in the song slides into another, although the player model can do it.
- Consequence: The biggest arrival in the chorus, the bridge into the shout, comes without the brass announcing it. The listener hears the trombones give up, then a reed pickup, then a stab out of nowhere. Dancers get no lift. The one thing only a slide can do is never heard. That a smear is the best use of this spot is my taste; the tailgate smear from the dominant up to the tonic is a documented trombone idiom.
- Suggested: In brass(), when eight == 2 && bar == 7 and the reeds lead, add a smear after the half-bar chord.
- Third trombone, or all three in unison: Ab3 (key 56, the dominant's root) from beat 3 of the bar, held to about beat 3.5.
- Then glide 0.25 to 0.35 s up to Db4 (key 61, the tonic), arriving on beat 1 of the last A and held 1 to 1.5 beats, so it is clear of the stab at 2.5.
- Mechanism: overlap the two keys by about 12 ms and set `c.v[kCueSlide]` to the glide's seconds on the second note.
- The source comment gives D4 in 1st to Ab3 in 7th on partial 5, so Ab3 in 7th to Db4 in 2nd is one sweep of the arm. The planner only picks an alternate for the arriving note, so set the public `fingering[56] = 1` for the Ab3 if that is the 7th-position alternate, and restore it afterwards.
- Weight about +2, growing (a taper under 0).
- Done when: Pitch track of the trombone alone over the join: a continuous rise from Ab3 to Db4 in 0.25 to 0.35 s, with no plateau over 60 ms on a note between and no gap over 30 ms, landing within 20 ms of beat 1. Then an A/B of 75 to 90 s of score 1's settings, with and without the smear.

### T43d93d99 No chord ever mixes sections: a muted trumpet, muted trombone and low clarinet are all available and never combined

- Where: `swing/engine.cc:665-690`; improvement, priority 0.15, severity 2.3, confirmed, 1 reviewer(s)
- Claim: Every harmony in the page is scored inside one family: reeds with reeds, six brass or three trombones, or four voices. No rule deals one chord across a trumpet, a trombone and a reed. The straight mute the horn model already has is never called from swing/.
- Consequence: The whistler's chorus opens on the same five-reed Miller blend the listener has just had for a whole chorus, only softer. The documented Ellington colour of Mood Indigo (1930), muted trumpet on top, muted trombone just under it and the clarinet far below, would mark the new chorus at once. It is the largest change of colour available from players already on the stand.
- Suggested: In the first A of a whistled chorus, replace the reed pads with three voices on the same pad rhythm. Trumpet 1, muted, takes the pad's top note (already 64 to 71). Trombone 1, muted, takes the next chord note under it (closeUnder v[1], about 60 to 68). The clarinet takes v[2] or v[3] an octave lower (about 50 to 57, its chalumeau). Send the brass through blow() and the clarinet through hold(). Set setMute(1) in tell() at the note's start, while the player is silent, and setMute(0) before the next open note. The mute's high-pass takes the lows away, so make up the level with blow()'s `lift`. Return to the five reeds in the second A.
- Done when: The note log for bars 1 to 8 of the whistled chorus shows exactly trumpet 1, trombone 1 and clarinet under the whistler, with the clarinet the lowest and at most key 57. The trio's A-weighted level is within 1.5 dB of the old pads and under the whistler. A/B 20 s from the last bar of the return into the whistler's first A.

### T16883dd9 One hi-hat colour for the whole song: open-closed from the first A to the shout, behind the whistler as behind the full band

- Where: `swing/engine.cc:865-874`; gap, priority 0.15, severity 2.3, confirmed, 1 reviewer(s)
- Claim: In swing the time is always the same: 46 on one and three, 42 on two and four, 46 on the skip. Only the velocity changes by a few steps. The foot's height for an open stroke has two values, 0.3 or 0.7, chosen by velocity alone, and nothing depends on the part of the chorus or on who has the tune.
- Consequence: The arrangement changes colour every eight bars (tune alone, soft answers, trombones, everyone), but the drummer does not. The last A is only a little louder instead of opening up, and the whistler and the singers get the same wash as the shout. A listener hears a loop after one chorus, even with the varied skip notes. Going tight behind a soloist and opening up for the last eight is a matter of style, and the values below are my taste.
- Suggested: Keep the rhythm and change the foot. Give the 46's opening a target for each part and front: 0.12 in the first A and behind a whistler or singers, 0.22 in the second A, 0.15 in the bridge, 0.45 in the last A, with accents staying at 0.7. Move it through a leaky integrator as bassLean_ and drumLean_ are, so that no step is heard. Carry it in the hat event's unused cue or shape field and pass it to footNext in tell(). As a second step, try the brush keys 43 and 47 in the bridge and compare.
- Done when: Render the hi-hat alone for one chorus. The level 0.15 to 0.25 s after the strokes on one and three, relative to their first 0.03 s, rises by at least 3 dB from the first A to the last A, with no jump at a bar line. A/B with the band over bars 22 to 26 (about 13 s): the shout is heard to open up.

### T308f3d91 Nobody converses with the soloist: no single-player fill behind whistler or singers, only block chords and a fixed section figure

- Where: `swing/engine.cc:523-553`; improvement, priority 0.15, severity 2.3, confirmed, 1 reviewer(s)
- Claim: Behind a soloist the page has pads, humming and the trombones' written table. No one instrument ever answers a phrase, and the hole after the first A is left without an answer at the default humour. The table is the same one the reeds' chorus just had, an octave down.
- Consequence: The soloist sounds like someone in front of a backing track. The listener misses the small reply that shows the band heard the phrase, and because the background is written the same every time, later rounds of the song bring nothing new behind the voice.
- Suggested: Add one obbligato player for the solo choruses. Use a short variant of lastWord() of 3 to 5 notes, starting after beat 25 and ending by 29.5, in bar 7-8 of the first A (where no glimpse is due), and optionally a 2 to 3 note reply under the long note at beat 12 of every other A. Behind the singers let it be the clarinet, written 77..86, above them. Behind the whistler let it be tenor 1, sounding 53..64, below him. That player leaves the pad for those beats, plays about 4 to 6 dB under the soloist and rests whenever the tune moves. Draw the notes from a random stream of its own, so every round differs.
- Done when: In a default 5-minute render, each solo chorus has at least one single-instrument phrase, starting only while the soloist holds a note of 2 beats or more or rests, none overlapping the pickup at beat 30, and no two rounds with identical notes. A/B bars 5-9 of the whistler's chorus (about 13 s) with and without it.

### Tcc29cba0 No place is the band's own ballroom on the air: no host's announcement, no theme under it

- Where: `swing/scenes.h:569-584`; gap, priority 0.15, severity 2.3, confirmed, 1 reviewer(s)
- Claim: Of the 27 places none is a dance hall heard over the radio. The one announcer is a railway loudspeaker between chimes, and no opening has the band playing softly under a voice and then coming up as the voice stops.
- Consequence: The page's subject is a dance band of about 1940, and the commonest way people at home met one was a hotel or ballroom remote: a murmur, a host's voice over the theme, then the band swelling. The first ten seconds never give that. They give a train, a telephone or a farm, but never the band in its own hall.
- Suggested: Add one place, 'On the air', using only existing sounds. Opening of 6 bars: kTalk at level 0.35, near 0.3 from beat 0 to 20, with kCup and kGlass once each. The reeds play the bridge's first line (tune.h kB, bars 1 to 4) as the band's theme from beat 0 at weight about -8 dB. kAnnouncer speaks from beat 3 to 15, without chimes. When he stops, the theme rises to its full level over bars 5 and 6 and stops on the dominant before the pickup. Returns: the same theme with a short word from him, one of about 2 s after the second chorus. Glimpse: a glass and a murmur. Farewell in endings.h: the murmur, far away. Append it just before kScenes so other places keep their endings.
- Done when: A/B the first 16 s of 'On the air' against 'Announcement' at 92 a minute. Asked where they are, a listener says a dance hall or a radio programme for the first and a station for the second. While the announcer speaks the reeds are at least 6 dB (A-weighted) under him, and at the last bar at least 6 dB over their own level at the start.

### T798d71e5 The 1940 rhythm guitar is heard through a jazz amplifier with its tone rolled off, though the model already computes the unamplified archtop

- Where: `swing/engine.cc:316-318`; improvement, priority 0.15, severity 2.3, confirmed, 1 reviewer(s)
- Claim: swing/README.md admits the amplifier, but the remedy is nearly free. The guitar's own radiated sound is computed on every sample and mixed about 20 dB under the amp. The page could use that sound alone.
- Consequence: The neck pickup and rolled-off tone give a round, dark, soloist's sound in the register of the bass, tenors and trombones. The dry wooden 'chk' that makes an archtop felt through a dance band is 20 dB under it. It blurs with the bass, and it is the least period-true sound in the rhythm section.
- Suggested: First try it by ear in the native render with PJ_EGTR_OUT=0 PJ_JAZZ_ACOUSTIC=20, then also PJ_JAZZ_VOICE=1. If it is liked, let the page's guitar be made that way (amp gain 0, acoustic share up, carved top) and set kBalance[kGuitar] again by the meter so it stays just under the hi-hat. Do this after the grips are mended, since a choked grip will be drier still.
- Done when: Solo guitar, 15 s of the first A, old and new matched in A-weighted level: the share of energy at 1 to 4 kHz in the first 50 ms of a stroke should clearly rise. Then A/B the full band for 15 s with the record at 0.8: the guitar should be missed when muted, but not picked out as a melody.

### T69459bfa The section's scoops are private dice throws, and the line's big push note can never have one

- Where: `swing/engine.cc:788-808`; gap, priority 0.15, severity 2.3, confirmed, 1 reviewer(s)
- Claim: The page gives the reeds no scoop of its own. What is heard is each saxophone model's random scoop, drawn separately per player. It is impossible on the tune's off-beat long notes (always played legato) and impossible for the clarinet that leads by default. The whistler and singers do get a planned scoop on exactly those notes.
- Consequence: In a sustained four-part chord one tenor may bend up from 60 cents under while the others start true, which is heard as one man out of tune and not as style. The note phrasing.h itself calls "the line's push and the heaviest" always starts dead straight. Playing scoops together, where the lead puts them, is much of what makes five reeds sound like one singer; the same tune whistled in the next chorus has it and the reeds do not.
- Suggested: Decide the scoop once per note in reed(), for all who play it, with the voices' own rule: off the beat, length over 1 beat, and at most one or two in four bars (for example the push at beat 2.5 but not the one at 10.5). Pass it in Shape as cents. After noteOn in tell(), overwrite the model's draw for every reed, the clarinet too: scoopAmt_, scoopRise_ and sinceScoop_ are public in ReedPlayer. A start is 50 cents for the lead and 40 for the others with a rise of 0.09 s. Set scoopAmt_ = 0 on every other note.
- Done when: Solo each reed in turn over bars 1 to 4, dry. At beat 2.5 all five start 30 to 60 cents low and are in tune by 0.12 s; at every other note no one starts more than 15 cents under because of a scoop. A/B 15 s of the first A: the push should sound said by one voice, without any single player heard as flat.

### Tb91d404e The second A's two-note brass answers have no colour: they are the place for a plunger "doo-wah"

- Where: `swing/brass.h:66-71`; improvement, priority 0.11, severity 2.0, confirmed, 1 reviewer(s)
- Claim: The soft answers are already written as a two-syllable word, short then heavier. But both notes are played with the same open bell, so the figure has rhythm and no speech.
- Consequence: The first time the brass speaks in the song, soft and between the tune's phrases, it sounds like a quieter version of the shout to come. A listener misses the most recognisable brass joke of the period; Ellington's 1932 "It Don't Mean a Thing" is the well-known doo-wah. It would also separate the second A from the last A by colour, not only by level. It comes before other mutes because the figure is already written and only three pairs need it.
- Suggested: Give each brass Player one low-pass section with a corner that moves, applied after p.phrase().
- Closed: corner about 600 Hz, Q about 2, so a vowel is heard.
- Open: corner about 6 kHz, Q 0.7.
- For the pairs in kAnswers only, play the first note closed. On the second start closed and open over 70 to 100 ms through a leaky integrator, so there is no step.
- Lift the closed note 3 to 4 dB to make up for what the hand takes.
- Leave the last figure at 25.5 to 26.5 open, so the band "takes the hand away" as it comes home.
Scale the depth by humour: about 0.3 in a serious song, 1 in a joking one.
- Done when: On the brass stem of the second A, the spectral centroid of each pair's second note rises by at least an octave within its first 120 ms, while the first note's stays low. The level between the two moves without a step. A/B of 36 to 56 s of score 1, with the plunger and open.

### T23c83031 Last eight of the singers' chorus: the tune is an inner voice, sung by one man under the mezzo and inside reed pads and trombones

- Where: `swing/engine.cc:735-763`; risk, priority 0.06, severity 2.3, uncertain, 1 reviewer(s)
- Claim: In bars 25-32 of a chorus led by the singers, the melody is given to the lead man alone, an octave down. The mezzo sings above him, and five reeds, three humming men and three trombones all sound in or around the octave of his line. Nothing gives the melody the top or a register of its own.
- Consequence: At the back of the hall, or through a hearing aid, the ear tends to take the top moving voice for the tune. In the closing eight bars of the third chorus, where the song should be plainest, the listener may follow the mezzo's harmony line and lose the melody.
- Suggested: In the `both` branch, swap the two. The mezzo takes the tune (n.key - 12, level 0.55, the key she already sings it at in her own phrases). The lead man takes the chord note next under it, `closeUnder(n.key - 12, chordAt(n.at))[1]`, at 0.42. If she should stay on top of him as now, at least extend the pads' rest for the duet to bars 25-32 (`bar_ < 16 || bar_ >= 24`).
- Done when: Render front=2, bars 25-32 (about 20 s at 92 a minute), before and after. A listener who does not know the tune hums back what they heard: it should be the written A melody. By meter: solo the tune's singer against all the others. In the third-octaves from 250 Hz to 2.5 kHz the tune should be at least level with the rest at its best band on every note of a beat or longer.

### Tf421f43f No way to put a dance-floor beat under the swinging band: the bridge from electro-swing is missing

- Where: `swing/dances.h:18-61`; improvement, priority 0.05, severity 2.3, uncertain, 1 reviewer(s)
- Claim: No choice gives a steady audible kick on four with an off-beat hat while the tune keeps swinging and the brass plays. The one thumping beat, the 'Loud car at the lights', exists only in openings, returns and half-bar glimpses, and is straight.
- Consequence: A listener who knows swing from remixes finds the beat they know for a few seconds in one of 27 places, then it drives away. Nothing on the page lets them keep it, so the step from the music they love to the real band is not offered.
- Suggested: Add a seventh dance, 'Electro swing', using what is there. hands: kUmp on 0..7 (level about 0.9), kTsi on every half beat between (about 0.6), kSnare on 1, 3, 5, 7 (about 0.5). Bass: short roots on the beats with the fifth on 3 and 7. Guitar: short strokes on 1, 3, 5, 7. steps: the swing entry's. In mannerOf give it tempo 124 and swing 0.62 in place of 0.5. Let brass() and brassHeard() accept this dance as they do swing. In page.html add ['Electro swing', 'The kick on every beat, and the band swings over it.'].
- Done when: Render 20 s from bar 25 (the last A) in the new dance and in Swing at the same tempo. In the new one a kick is plainly audible on every beat, the off-beat eighth falls at 0.62 of the beat (within 0.02), and the brass's shout is there. A/B with a listener who knows electro-swing: they name the style unprompted.
