# Drumming: a review by 20 experts, 2026-12-30

How to make the drums and percussion more real and more expressive, how the percussionists work with the director and the rest of the
orchestra or band, and how bass, piano and drums can convey one emotion together.

Findings only: nothing in the instruments was changed. 20 experts (listed at the end) each read a copy of the whole project; every finding
went through a separate check that tried to refute it. 79 findings became 63 distinct ones; the checker confirmed 61 and left 2 uncertain.
**Nobody has listened to anything for this**: the experts read the sources. The sizes they suggest (dB, ms) are starting points for the ear.

"By running" and "by reading" below mark what was checked once more by hand, after the experts. Line numbers are those of the review's copy,
`/home/jyrki/lenses/runs/drumming-2026-12-30/drumming/snapshot/` (main at 5e4ad2c with the big band's rip, sticks and shout changes, which were not yet committed).

## Summary

**Most of the drummer's planning exists only in jazz time; in pop, rock, funk and soul the kick and snare have next to none. And nowhere is
there an emotion that all three of the rhythm section share.** Before building on that, a few errors should go: in some pieces the drums now silence the director altogether.

### Two errors confirmed by running a small test tune

1. **A jazz piece's added ending sends the director away.** In a trio on the grid (one velocity, 140 a minute) the director planned a jazz
   reading, a final ritardando of 18 % and a held last chord. Then the drummer's three added snare strokes, all on one tick, made it give up:
   "director: the events' times are not their ticks': it stays out". It concerns the files where the director would act; where a file has its
   own performance the director stays out anyway. (T04a5aa6b)
2. **One stroke of a triangle takes the rubato from a string quartet.** Without it: "5 phrases pressing into their crests and leaning on them,
   the time given back" and volume lines "(Classical)". With one triangle stroke in 24 bars: no such phrases, and volume lines "(pop)". Any
   stroke on channel 10 counts as a drummer who keeps the time. The change of volume lines was found in this test, not by the experts.
   (T5111215b)

### What I would do, in this order

| Step | What | Findings | Why first |
|---|---|---|---|
| 1 | Give the added strokes their own ticks; ask "does someone keep the time here?" by phrase, by kit and stroke pattern, not "is there any drum?" | T04a5aa6b, T5111215b, T96ec9787, Tae4bdbd8 | Errors; every player gains; little code |
| 2 | One band level that all listen to: summed energy a bar, with the winds' and strings' crescendos in it, for ride, grooves and pocket | T51f84025, Teb32cd82, Tcc69fea8, T659c4d99 | Everything after this depends on hearing the band rightly |
| 3 | Meet on the hits: piano chord, kick, bass and snare with one common offset | T699d3607, T706cfd3a | Heard on the strongest strokes |
| 4 | Look ahead: the ride eases before a quiet entry; the drummer sets up and kicks the brass figures; phrases counted from where they begin | Tafcc1e74, Tab3f7e62, T8bdb122e, Taaba3177 | The most "a person is playing" for the effort |
| 5 | A second shared value beside the drive, dark to bright, given to all three players | T926a95e1, T71319d8a | The answer to the question of emotions, below |
| 6 | A small plan for kick, snare and bass in straight time | T7024f4e0, T9e2a2f2b | Pop, rock, funk and soul have no such player now |
| 7 | The trio in one room, at a trio's distances | T608bfafa, Tb1da337a | Small change; needs the ear |

Steps 1 to 3 repair or reuse what exists. Steps 4 to 6 add behaviour and should come one at a time, each with an A/B pair.

### Emotions carried by bass, piano and drums together

The drive (energy) alone puts sorrow with calm, and anger with joy. With a second slow value from dark to bright, found once by the director
for each eight bars, the three can move together through means they already have. This table joins several experts' proposals:

| | Low energy | High energy |
|---|---|---|
| **Dark** | *Sorrow*: longer bass and piano notes, skip notes softer, a shallower swing, the band a little behind the beat, no added ghost notes | *Anger, menace*: shorter notes, the players tighter together, kick and the piano's left hand a little heavier, fewer ornaments |
| **Bright** | *Tenderness, calm*: light skips, the snare leaves room, much air | *Joy*: off-beats lifted, more ghosts and ornaments, a livelier swing |

- **Silence is a cue as well**: a hole the bassist leaves is known to nobody (T57c8d5d5), and the breath before a final chord is taken by the
  drummer alone (T4f74fb46).
- **Dark and bright must not be only major and minor**: local harmony, register, tempo and hardness together, or a minor blues becomes sad.
- **Measure it**: for each player level, note length, density, lean, brightness and silence by eight bars; two emotions should differ in all
  three players, in ways that go together (T71319d8a).
- Awe and playfulness have no finding of their own: awe would need the room and the low percussion to change within a piece (T72aab57c), and
  playfulness answers between the players (group C).

### On the 2 dB lift under the brass's shout

Three experts note that the lift is a fader's, while the bassist, the pianist and the drummer's timing follow another idea of "shout"
(T5e6ef765). They propose the same 2 dB as harder strokes, which also brighten the drums, and to let bass and piano know of it. That is worth
trying as a B once the present lift has been heard.

### What to be careful with

- The checker is the same model as the experts and refuted none of the 66 findings it first had, apart from two false ones planted to test it. Read the source before acting on
  a finding not marked below.
- The groups B to D ask for many small rules. One shared value read by many is better than ten rules: steps 2 and 5 replace several findings.
- Not to be undone: the microtiming agreement, the beat variation by phrase form, the brushes, the trio's balance. No finding proposes it.


## All findings by subject

Within a group in the order of the review's own priority (0 .. 1; severity 1 .. 5).

### A. The director is switched off, or misled, by the drums

One stroke of percussion can change how the whole orchestra or band is led. These are errors, small to repair, and heard in every player.

#### T04a5aa6b The jazz drummer's added ending makes the director stay out of the whole piece: its strokes carry ticks that do not match their times

- Where: `src/midifile.cc:2807-2816`; defect, priority 0.73, severity 4.0, confirmed. Checked again **by running**.
- By: Composer and arranger
- Claim: In every jazz-band or brush-kit file with a final note, the ending block adds three triplet snare strokes at different times, and their releases, all with the same file tick. The later check that every event's time equals its tick then fails, so dir.acts and dir.self are set to false for the whole piece. The band loses the final ritardando, the fermatas, the held last chord and the winds' own phrasing.
- What is heard: A quantized trio or quartet file, the case the director exists for, reaches its last chord at full tempo. The drummer plays a setup triplet and leaves a beat open, but piano, bass and drums do not broaden together, and the last chord is not lengthened. In a played-in jazz file with a sax or trumpet, the winds' own reading is dropped as well. The added ending meant to make the band land together removes the shared time that would do it.
- Suggested: Give each added event its own tick from its time through song.tempo: beat = x.beat + (t - x.t) / x.len, tick = lround(beat * song.div). Do this for the triplet, the final hits and the swirls, both note-on and release. The ending's strokes then ride the director's ritardando with the band. Listen once to the ending afterwards, because jazz files will now get the 22 % ritardando of director.cc:2675. If that is too much for an up-tempo tune, scale ritDepth down for d.jazz above about 160 bpm.
- Done when: Play a quantized, flat-velocity piano, upright bass and drums file. The log must not print "the events' times are not their ticks': it stays out". PJ_TEMPO_DUMP should list the slowing over the last bars, and the rendered onsets should follow it. The three setup strokes must stay a third of a (slowed) beat apart. A/B the last four bars.

#### T5111215b A single percussion stroke on channel 10 switches off the whole orchestra's rubato and phrase-end slowing

- Where: `src/director.cc:2684-2753`; defect, priority 0.56, severity 3.5, confirmed. Checked again **by running**.
- By: Principal orchestral percussionist; Timpanist; Psychologist of emotion in groups
- Claim: The director's tempo expression (push to the crest, linger, pay back; phrase-final broadening; the -rubato arches) runs only if `in.drums.empty()`. DirInput::drums holds every channel 10 note, so one cymbal clash, triangle or drum-channel timpani note anywhere counts as a drummer keeping time.
- What is heard: Tempo is the strongest shared cue for sorrow, tenderness and awe, and it is lost exactly in the big orchestral pieces that use percussion for awe. The strings still swell, but in strict time, so the expression sounds dynamic only and the climax with the cymbal is less prepared than the same piece without it.
- Suggested: Replace `in.drums.empty()` in these three tests with 'no timekeeper in this phrase'. A phrase has a timekeeper when keys 35, 36, 37-40, 42, 44, 46, 51, 53 or 59 sound on at least half of its beats in most of its bars. Decide it per phrase, so a march section stays strict and the lyrical section after it breathes. For a conducted orchestra (d.conducted > 0) with sparse percussion, keep the full amounts. The percussion strokes move with the shared tempo map already, so they stay together with the band.
- Done when: Take a quantized Romantic score with no channel 10. Print the summary, then add one key 49 stroke and print again. The number of phrases with rubato and final slowing must be unchanged; today it drops to 0. A file with a full drum kit pattern must still show none. A/B listening of the 16 bars around the climax.

#### T96ec9787 Orchestra kit timpani on F#2, Ab2, Bb2 and Eb3 and its second hand cymbal are counted as hi-hat and ride, so a symphony is read as a band and loses its conductor

- Where: `src/director.cc:337-396`; defect, priority 0.54, severity 3.4, confirmed. Checked again **by reading**.
- By: Principal orchestral percussionist; Timpanist
- Claim: The director's test for a drum kit keeping time counts drum-channel keys 42, 44, 46, 51 and 59 without knowing the kit program. On the Orchestra kit (program 48) keys 42, 44, 46 and 51 are kettledrums and 59 is the hand-clashed pair. 16 such strokes set the idiom to "Band" and rule out the orchestra reading.
- What is heard: In Eb, Bb, Ab or F# the orchestra plays with no hairpins to phrase climaxes (the arc loop at director.cc:821 needs `d.idiom.empty()`), no conductor's shared shaping and no Classical ornaments. The same music in D or C has all of them. The whole orchestra turns flat because of which two notes the timpanist tuned to.
- Suggested: Leave Orchestra kit strokes out of the timekeeping counts. Give DirInput.drums the kit program, or fill a second list for timekeeping. For program 48 (not XG), map keys 27/28/29 to 42/44/46 and 30 to 51, as drumFor does, and drop 41..53, 57 and 59. Use that list in readJazz, readIdiom and the orchestra test. The later key tests on the drum channel (midifile.cc:5122, 5130, 7472, 7506) need the same mapping.
- Done when: Take a gridded orchestral file of five or more parts with 20 or more timpani strokes on keys 46 and 51, program 48. The director's summary should not say "Band: a drum kit keeping time" and should report the conductor. Transpose the file down a semitone (45 and 50): idiom, conductor share, phrase count and level arc should be the same in both.

#### Tae4bdbd8 A stop-time break is read as a fermata: the director stretches the tempo about 1.6x under the drummer's own fill, because the test never looks at the drum strokes

- Where: `src/director.cc:2650-2663`; defect, priority 0.51, severity 3.3, confirmed. Checked again **by reading**.
- By: Conductor
- Claim: The fermata detector decides that 'nothing else may sound through' a held chord by checking only the pitched notes (nt). The drum strokes, which it has in in.drums, are not consulted. A band hit held for two beats or more and followed by half a beat or more of rest, with the drummer filling or keeping time through it, is therefore played as a fermata, and the drum fill is slowed with it.
- What is heard: The break is where the drummer alone carries the pulse into the next section. The listener hears the time collapse by more than a third during the fill and snap back at the downbeat, so the drummer seems to lose the beat at the most exposed place in the form.
- Suggested: In the fermata test, also look at in.drums between T + div/8 and the next pitched onset nt[j].tick. If two or more strokes at distinct ticks fall there (excluding those within div/8 of either end), someone is keeping the time: add no stretches and no d.fermatas entry. A lone cymbal or a held roll with the chord may still be a fermata. Print it in the summary as 'a break: the drummer keeps the time'.
- Done when: Render the failing case with PJ_TEMPO_DUMP set: seconds per quarter must stay 0.5 through bar 8 and the bar before it, and the summary must name no fermata there. The same file with the drums silent in bar 8 must still show the x1.6 hold.

#### T8e29b750 The jazz ending deletes every drum stroke after the last chord, including a written cymbal roll under the held chord

- Where: `src/midifile.cc:2799-2806`; defect, priority 0.41, severity 3.0, confirmed. Checked again **by reading**.
- By: Cymbalist
- Claim: In a jazz-band file, or with the Brush kit, every drum note later than 30 ms after the detected final chord is skipped, whatever it is. A held-chord ending with the file's own cymbal roll, swell or late choke-and-hit loses it, even when the drummer plays with sticks.
- What is heard: The big ending collapses: the band holds its chord over one decaying crash, and the closing hit with the leader never comes. This is the most exposed moment the cymbals have in the piece.
- Suggested: Skip only what is time-keeping: strokes after `final` on 51/53/59/42/44/46 that continue the previous bars' pattern at beat or skip spacing. Keep a roll (6 or more strokes on cymbals, snare or toms with gaps under 0.13 s) and any stroke within 50 ms of the held chord's release, as long as the pitched chord is still sounding. With brushes, play the kept roll as a swell on the cymbal, not as separate sweeps.
- Done when: Use a jazz-band file with a 4 s last chord, a written roll on 49 under it and a kick-and-crash at the cut-off. The log's count of strokes removed after the final note should exclude the roll and the last hit, and both should be audible in the render. A file whose ride pattern merely runs on past the last chord should still be silenced.

#### T5a93d364 A written-out timpani roll through the final chord hides that chord from the director: the ritardando runs on inside it, the roll slows down, and the chord is not held

- Where: `src/director.cc:438-439`; defect, priority 0.30, severity 3.3, confirmed.
- By: Timpanist
- Claim: The director finds 'the last chord' as the tick of the last note-on in any melodic part. If the timpani (GM 48) roll through the final chord in written strokes, that tick is the roll's last stroke, not the chord. The final ritardando is then centred inside the sustained chord, and the 'last chord held' stretch applies only to the last roll stroke. The same roll also stops a mid-piece fermata from being recognised.
- What is heard: This is the most common orchestral ending: tutti chord with timpani roll. The orchestra reaches the chord almost in tempo, the chord is about a quarter shorter than the same ending without a roll (about 2.3 s against 3.0 s for a whole note at 120), and the only thing heard slowing is the drum. A timpanist keeps or tightens the roll there while the conductor holds the chord.
- Suggested: Before the timing is planned, build a view of the notes in which a run of strokes on one key of a struck part (timpani, and other drums that roll), each under about 140 ms after the last (the player's own roll limit in timpani.cc), counts as one note from its first stroke to its last note-off. Use that view for lastOn, for the fermata test and for the general-rest test. Inside a stretched chord, keep the roll's stroke rate at its natural value (rollRate: 10 (f/110)^0.4 times 0.85 to 1.2 by level) by adding strokes, instead of spreading the written ones by the tempo factor.
- Done when: Make two flat, quantized orchestral files that differ only in the timpani's last bar: a whole note, or 32nds. Compare PJ_TEMPO_DUMP: the tempo factor just before the final chord and across it should agree within 1 % (now about 1.06 against 1.22 before it). The gaps between roll strokes in the final chord should not grow by more than 5 %. Repeat with a fermata chord in mid-piece followed by a half-beat rest: the fermata should be found in both files.

#### Te2e203f4 The same timpani part plays without the director's accents and 4.4 dB louder when it sits on the Orchestra kit, where the program itself moves tracks named Timpani

- Where: `src/midifile.cc:761-778`; defect, priority 0.29, severity 3.0, confirmed.
- By: Principal orchestral percussionist; Timpanist
- Claim: Kettledrums played through the drum channel get none of the director's cues and not the timpani's General MIDI level trim. The same notes on program 47 (counted from 0) get both. For a channel-10 track named "Timpani" the program chooses the drum-channel route itself whenever all the notes lie in keys 41..53.
- What is heard: The timpani sit about 4 dB too far forward in the orchestra and strike every written velocity alike. They do not lean on the downbeat, the climax or a dissonance with the bass and brass they double. Whether this happens depends on which channel the file used, or on one note outside F2..F3.
- Suggested: For a channel 10 whose notes are all the timpani's, always take the melodic route (`to = 47`), which exists and works. For a real Orchestra kit mixed with other percussion, move keys 41..53 to a free melodic channel on program 47 when the file is read, copying channel 10's volume, pan and expression. If no channel is free, at least apply the timpani's gmLevelDb to that part in the mix.
- Done when: Render one orchestral file twice, with its timpani on channel 10 under program 48 and on a free channel under program 47, both with the same velocities and CC 7. With -only on the timpani, the two should agree within 0.5 dB in loudness and have the same stroke velocities after the director. Now they should differ by about 4.4 dB plus the accents.

#### Teb50dcd4 After a change of time signature the drummer, bassist and hi-hat foot still count bars of the first signature, so the 2-and-4 lean and the 8-bar form land on the wrong beats

- Where: `src/midifile.cc:5150-5150`; defect, priority 0.24, severity 3.0, confirmed.
- By: Conductor
- Claim: The song's full meter map (song.meters) is read and used for other parts' metric weights, but the rhythm-section planners receive a single beatsPerBar from song.barTicks, the first signature, and count bars from beat 0. One inserted 3/4, 5/4 or 2/4 bar shifts every bar and 8-bar phrase after it for the rest of the piece.
- What is heard: From the odd bar to the end the drummer accents against the band and marks the form in the wrong place. The melodic instruments, weighted by the true meter map, disagree with the kit.
- Suggested: Make one shared bar map from song.meters (beat -> bar index, beat in bar, that bar's length), using the counting already in meterWeightAt (MeterPlace), and hand it to planRide, planGrooves' phrase index, planPocket, planSnareGhosts and planHats in place of the floor(b / bpb) arithmetic. Restart the 8-bar count at a signature that lasts 8 bars or more; count a lone odd bar as one bar of the phrase. With one signature it must give the same numbers as now.
- Done when: Render a flat 4/4 ride pattern with one 3/4 bar at bar 16. The mean ride velocity on written beats 2 and 4 must exceed that on 1 and 3 by the same amount in bars 17-32 as in bars 1-15 (it is now reversed). A file with a single signature must produce identical events.

#### T4f74fb46 The breath before a jazz ending's final chord is taken by the drummer alone: piano and bass are not told and play or ring through it

- Where: `src/midifile.cc:2799-2819`; gap, priority 0.18, severity 2.0, confirmed.
- By: Pianist of the rhythm section
- Claim: At a jazz band's ending the drummer clears the last beat before the final note ('the breath') and sets it up with a snare triplet. The code changes channel 10 only. Pianist and bassist get no cue from it, so a held or pedalled piano chord and the bass's last quarter fill the silence the drummer has made.
- What is heard: The listener hears the drums drop out for a beat and no shared breath. The hole sounds like a missing stroke, and the final chord arrives with less preparation than the drummer's figure promises.
- Suggested: Where this ending is planned, publish the breath's start. In the same step, end the pianist's and bassist's notes that are held or begun before it at about 0.35 of a beat before the final note, with the pedal up at the same place. Delete no notes: a written pickup inside the last beat stays, and then the drummer's gap could give way to it. Skip it where the piano plays a flourish alone over the last bar.
- Done when: On a gridded trio ending with a held dominant, PJ_PLAY_DUMP should show piano and bass note-offs and the pedal-up 0.3 to 0.4 of a beat before the final chord. The dry mix in that window should fall 10 dB or more below the preceding beat. A written pickup into the final chord must still sound. Compare by ear with the present ending.

### B. One intention for bass, piano and drums (the emotions)

What the three share today is one number, the pocket's drive, which exists only in jazz time and moves mostly milliseconds. It tells calm from energetic, not sorrow from calm or anger from joy.

#### Tcc69fea8 In jazz only the ride and hi-hat follow the band's level; the same drummer's comping snare and bass drum stay at the file's velocities

- Where: `src/rideplan.cc:404-407`; gap, priority 0.41, severity 3.0, confirmed. Checked again **by reading**.
- By: Pianist of the rhythm section
- Claim: planRide is the drummer's dynamic ear in jazz: it moves strokes by up to +-4 dB with the pitched parts' velocity over the last bar. It handles only keys 51, 59, 53, 42, 44 and 46. Written snare (37-40), kick (35, 36), tom and crash strokes get timing from planPocket and no level from the band. One drummer's hands and feet therefore follow different dynamic curves as the piano builds or drops.
- What is heard: When the piano comes down, the cymbal comes down with it and the snare comments and bass drum stick out over the soft voicings. When the piano builds, the ride rises alone and the comping does not push. The listener hears piano, ride, and snare with kick as separate dynamic curves instead of one trio.
- Suggested: Use the same `follow` for the rest of the kit in jazz time: the comping snare and toms at the full amount, the feathered kick at half, and accents, bombs and crashes at half so that they still speak. Halve it for a played-in part, as the ride's is. Take the ghosts' velocity from the ride's median in their own 8 bars instead of the piece's. PJ_RIDE_FOLLOW can scale it all.
- Done when: Take a gridded trio with flat drums whose piano alternates velocity 60 and 90 by 8 bars. Measure the mean level of ride, snare and kick by phrase. Snare minus ride should stay within 1.5 dB between soft and loud phrases, where today it drifts by the ride's whole following. A/B the soft chorus by ear.

#### T7024f4e0 Outside jazz time the kick and snare have no player: no pocket, no beat weights, no verse/chorus change, although Groove.md marks the pop loosening as built

- Where: `src/midifile.cc:5112-5463`; gap, priority 0.33, severity 3.5, confirmed.
- By: Session drummer of pop, rock and soul; Microtiming and groove scientist; Specialist of variation
- Claim: All planning of how the drummer places and weighs strokes (planGrooves, planRide, planSnareGhosts, planPocket) runs only under jazzTime. In a pop, rock, funk or soul file the kick (35/36) and snare (38/40) get no velocity plan and no timing plan by beat, bar or section. The only general change is the kick's constant 6 ms lead. A one-velocity backbeat is therefore the same requested stroke at the same grid point from first verse to last chorus.
- What is heard: In a gridded pop song such as Billie Jean (PopDrums.md 12: snare 110 with no spread), the listener hears a programmed kick and snare under players who breathe. Beat 1 weighs no more than the 'and' of 4. The chorus differs from the verse only by the notes the file adds. The drummer and bassist share no lean that could settle in a verse and drive in a chorus.
- Suggested: Add a small straight-time plan beside the jazz block, for sticks, not jazz, not Latin, not Arabic, where drumsGridded holds and the drum has at most 3 velocities. Reuse planGrooves' 8-bar phrase levels (computed for these files too) and M.6's sizes.
- Kick: beat 1 +0.5 dB, beat 3 +0.3, off-beat eighths -1, sixteenth pick-ups -1.5.
- Backbeat: 0.5 dB SD, half of it slow.
- Both: +-1 to 1.5 dB by phrase level, eased over the last bar before a change.
- Time: a shared kit drift of 3 ms SD over 5 to 30 s that returns to 0 at each section's first downbeat, plus 2 ms per stroke. The electric bass takes the same drift.
Leave played-in files as they are. Correct Groove.md line 79 until it exists.
- Done when: Render a gridded backbeat file with PJ_PLAY_DUMP before and after. Before: all 38s have one velocity and lie on the grid, and all 36s have one velocity and one constant lead. After: velocities by beat position show the listed offsets, verse and chorus phrase medians differ by 1 to 3 dB, timing SD is 2 to 4 ms and kick-to-bass spread on shared onsets stays under 3 ms. A jazz file's dump is unchanged. A/B a verse into a chorus.

#### T51f84025 The band's 'level' that drives ride, grooves and pocket is a mean velocity per note, so a band that thickens reads as unchanged or quieter; the reported '+-4 dB' following is about 1 dB in practice

- Where: `src/rideplan.cc:474-587`; defect, priority 0.32, severity 3.4, confirmed. Checked again **by reading**.
- By: Composer and arranger; Listening-test designer
- Claim: planRide, planGrooves and planPocket all measure the band's energy as the average velocity of the pitched notes. Entering players do not raise it, and backing softer than the lead lowers it. The ride therefore stays level or gets softer as the arrangement fills, no shout is found and the drive falls. The gain is also only 0.12 dB per velocity step, so the printed +-4 dB is a clamp that needs a 33-step change of the mean.
- What is heard: In a jazz file where the horns enter behind the soloist, or the last chorus is a tutti, the listener hears the drummer stay flat or back off just as the band grows. The pocket relaxes there as well. The printed line still says the drummer follows by +-4 dB, so the log passes while the collaboration is wrong.
- Suggested: Use one shared band-level function for the three plans, taking hatplan's form: 10 log10 of the summed (velocity/127)^2 over a bar, two bars smoothed, with each channel's CC7/CC11 included, in dB against the piece's median bar. Follow it at about 0.4 dB per dB, clamped at +-4 dB. Re-express the shout threshold and the L and R divisors in dB (start with a shout at +3 dB over the median, L full scale at 6 dB, R at 5 dB). Under a singer or a bass solo keep the present restraint. Print the applied follow range (minimum, median, maximum), not the clamp.
- Done when: Make a 32-bar gridded swing file: 16 bars of lead at velocity 100 over walking bass and a flat ride, then the same with three horns at 80. With PJ_PLAY_DUMP, compare the mean ride velocity on beats 1 to 4, converted by the ride's curve. Today the second half is softer; wanted is +1.5 to +3 dB. On ten jazz files, the correlation by bar between the ride's level and the rendered level of the band without drums should be at least 0.6, with a lag of no more than one bar.

#### Teb32cd82 The drummer does not hear the horns' and strings' written crescendo: their dynamics are moved out of the keys into the director's level curve before the grooves, ride, swing and pocket read the band's loudness

- Where: `src/midifile.cc:4482-4507`; defect, priority 0.30, severity 3.3, confirmed. Checked again **by reading**.
- By: Conductor
- Claim: For every part that holds its tone (brass, saxes, brass section, strings, voices), the director takes the slow line out of the key velocities and puts it in dirLevel. The jazz drummer's readings all run afterwards and measure the band only by Event.b, never by dirLevel. The groove by 8 bars (g/p/s), planRide's level following, the swing's dynamics and planPocket's drive therefore miss a sustained rise or fall made by those parts.
- What is heard: In the climactic chorus the horns grow by several dB, but the ride's 2 and 4, the hi-hat foot, the swing's width and the bass-drum/bass drive stay as in the head. The rhythm section does not lift with the band, and if only the piano or guitar varies it follows that part instead of the horns.
- Suggested: Build one 'heard velocity' per pitched note once, after the director, and pass it to all four readers in place of e.b: for a channel with dir.lined or a non-empty dirLevel whose key was replaced, v = e.b * 10^(20 * (level(t) - 0.5) / 33.3), clamped to 1..127 (20 dB a unit of level, 33.3 dB a decade of velocity, as director.cc already states). Leave e.b itself untouched, so nothing is applied twice in the sound. Channels whose level already went into the keys (line 3897) keep e.b.
- Done when: On the 70 -> 105 big-band file, the printed line 'the grooves by 8 bars' must show s for the loud chorus where it now shows p. The ride's mean level there must rise by 1 to 4 dB over the head, and an A/B of the eight bars before and after the chorus's entry should make the lift audible. A trio file with no held parts must be unchanged.

#### Tb2fb9d96 The director's hush for thin, slow phrases reaches strings, trumpets and piano, but not the drums or the plucked bass

- Where: `src/midifile.cc:7136-7161`; gap, priority 0.25, severity 2.3, confirmed.
- By: Psychologist of emotion in groups
- Claim: The director marks the thin or echoing phrases of a slow piece as muted (dir.mutes). Bowed strings, trumpets, clavinet and the pianist's soft pedal answer. The drum channel and the plucked basses are never told, although the kick and the toms already implement a mute that the soft pedal controller would operate.
- What is heard: Tenderness needs level, brightness and density to fall together. Here two sections turn inward while the kick, ride and bass keep their open colour, so in the quietest phrases the rhythm section stands out more, which is the opposite of the intention.
- Suggested: Where dir.acts and a mute span begins or ends, also write the hush for the rhythm section:
- CC 67 at about 64 on channel 10, so the kick and toms damp by half.
- Drum velocities in the span x0.85 (about -2.4 dB on the 33.3 dB a decade curve), the ride's skips x0.75, and no added ghosts, fills or cymbal swirls.
- The plucked bass x0.9 in velocity, its notes held to the next one.
Ease in over one beat at the phrase border and let go at the same tick as the strings and the pedal. Skip it where the file has its own CC 67 or varied drum velocities. One knob.
- Done when: On such a file, compare the muted phrase with the phrase before it for each part: level and spectral centroid. Today strings and piano fall and the drums and bass stay within 0.5 dB. Afterwards all four fall in the same bar, and the drums' level relative to the piano does not rise in the muted phrase. A/B listening of the two phrases.

#### T5e6ef765 The brass shout lifts the drummer's fader only; the bassist, the pianist and the drummer's own timing follow a different definition of 'shout'

- Where: `src/midifile.cc:13265-13296`; defect, priority 0.17, severity 2.5, confirmed. Checked again **by reading**.
- By: Psychologist of emotion in groups; Conductor; Chamber musician
- Claim: There are two unconnected shout readings. BrassPlan::shouts (a brass group outside a solo with a note at velocity 100 or more) drives only a +2 dB gain on the drum channel. The groove 's' (an 8-bar phrase whose mean velocity over all pitched parts is in the top quarter and 6 over the median) drives swing, lean, the pocket and the bassist's choices. They often disagree about the same bars.
- What is heard: At the most exultant moments one player gets louder and the other two do not react. The shout sounds like a mixer move on the drums, not like a rhythm section digging in together.
- Suggested: Find the brass shout spans before planGrooves (the same rule: big band brass, not under a solo, velocity 100 or more) and use them twice:
- Add +0.5 to u in the beats they cover, and from one beat before, in place of the 8-bar 's' term where both apply.
- In those beats forbid kOmit, hold the bass's 1 and 3 at full length with +1 dB of velocity, and give the pianist's comping chords +1 dB, shorter by 10 %.
Give the drummer's +2 dB as velocity on the snare, kick and crash strokes in the span (about +15 % velocity on the 33.3 dB a decade curve) and drop the fader lift by the same amount, so the total the owner asked for stays.
- Done when: On a big band file with two-bar shouts between solo phrases, print for each shout span: the drive u, bass omissions, bass and piano mean velocity, and the drums' level. Today only the last changes. Afterwards all four move in the same bars, no bass quarter is omitted inside a span, and the drums' level rise stays 2 dB within 0.5 dB. A/B against the present render.

#### T72aab57c The band's depth never changes inside a piece: room, distance and wet share of drums, bass and piano are fixed before the first note

- Where: `src/midifile.cc:9536-9575`; gap, priority 0.15, severity 2.3, confirmed.
- By: Recording and concert sound engineer
- Claim: Every part's RoomSpec (volume, decay, listener distance, back, wetRatio) is chosen once from whole-file statistics and passed to the Ensemble constructor. Room::wetGain_ and micGain_ are set in the Room constructor and no cue moves them afterwards. So the ratio of direct to reverberant sound of the kit, bass and piano is the same in a whispered verse, the climax and the ending. The only planned change of nearness over time is the riff guitar's `nearer`.
- What is heard: A listener hears tenderness and climax from the same seat. A quiet verse does not come close and dry, and a chorus or an awe-struck climax does not open into a larger space. Emotion moves level and timing but not space, and drums, bass and piano share no spatial gesture at section changes.
- Suggested: Add Room::setDepth(dB), a smoothed gain on the late field (wetGain_) with an opposite small trim on the direct paths so the total power is kept. Drive it for channel 9, the bass and the pianos from one shared curve per bar: the director's level curve or section fullness (planKnobRide's `full` vector already counts it per bar). Start with about -2.5 dB late field in the quietest sections and +2 dB at the climax, moving over 1 to 2 bars before the section line, with a slow rise in the last held chord. Put it behind a knob, where 0 is as now.
- Done when: Render a song with a sparse verse and a full chorus with the curve on and off. For the drum, bass and piano stems, compare the ratio of late to early energy after isolated strokes in verse and chorus: today it is equal for the same drum and velocity, and with the curve it should differ by about 4 dB with K-weighted loudness within 0.5 dB. Then an A/B listen across the section change.

#### T659c4d99 The ride and hi-hat grow with the band and into the 8-bar top, but the bass and the feathered kick under them stay at typed velocity

- Where: `src/rideplan.cc:585-636`; gap, priority 0.15, severity 2.3, confirmed.
- By: Bassist
- Claim: In jazz time planRide gives the drummer's cymbals and foot a dynamic course: up to +-4 dB following the band, a rise through bar 8, a stronger top of the eight, and the foot by groove. No equivalent reaches the plucked bass or the bass drum. The bass's only level change is a fixed 5 to 6 % on beat 4.
- What is heard: In a gridded trio or quartet file the cymbals swell towards the top of each eight and lift in the shout, while the walking bass and feathered kick stay flat. The kit appears to get brighter instead of the rhythm section getting bigger. In a grounded phrase after a shout the foot drops 1.6 dB but the bass does not come down with it.
- Suggested: Return the slow part of planRide's course by beat (follow, plus the bar-8 rise and the 8- and 4-bar tops) alongside the plan. Apply 0.5 to 0.6 of it, in dB, to the bass's note velocities and 0.5 of it to the feathered, non-bomb kicks. Limit it to +-2.5 dB for flat or gridded parts and give a part with its own dynamics a third. Exclude the bass's own notes from the band level it follows, so it does not chase itself.
- Done when: On a quartet file with constant velocities for bass, kick and ride but a melody that grows by 15 velocity, log the per-bar level of all three. Bass and feathered kick should correlate with the ride's course at r > 0.8, with bar 8 at least 0.5 dB over bar 5 in each. A/B the last 8 bars into a shout.

#### T926a95e1 Joy, sorrow and tenderness are read privately by the castanets, the guitar's tuning and the singer; bass, piano and drums share only one energy number, so sorrow equals calm and anger equals joy

- Where: `src/rideplan.cc:829-858`; gap, priority 0.12, severity 2.7, confirmed. Checked again **by reading**.
- By: Psychologist of emotion in groups
- Claim: The only state the bassist, drummer and pianist share is the drive u, built from tempo, groove kind and mean velocity. No reading of dark against bright reaches them, although three other players each compute one for themselves by three different rules. Outside jazz time even u does not exist.
- What is heard: A listener hears more or less energy from the rhythm section, never which feeling. A lament is accompanied like a lullaby, and a menacing minor vamp like a cheerful one. A tender singer or a guitar tuned dark sits over a trio that has not been told.
- Suggested: Add one slow value beside the drive: v (-1 dark .. +1 bright), by 8-bar phrase, computed once in the director and stored in Direction. Start from CastanetTurn::play's terms (mode, tempo, hardness) and use the local mode of the phrase's pitch classes, not only the piece's key. Smooth it over 4 beats as the pocket is.
Map it in small steps to all three players through what they already have:
- Dark and low drive (sorrow): bass and piano note lengths x1.05, skip notes 2 dB softer, swing depth x0.85, common lean m +3 ms, no added snare ghosts.
- Bright and low drive (tenderness): as now, with the skips light.
- Dark and high drive (anger, menace): lengths x0.9, spread s halved, the kick and the piano's left hand +1 dB, ornaments fewer.
- Bright and high drive (joy): off-beats +1 dB, ghosts and ornaments x1.3.
Let the castanets, the guitar and the singer's delivery read the same v. Print it in the summary. One knob, 0 giving today's playing.
- Done when: Render the same trio file in major and in parallel minor. Today the pocket line, note lengths and drum velocities are the same. After the change, bass length, skip level and lean must all move in the stated direction in the same phrases. A/B: four 16-bar excerpts (slow or fast, major or minor); a listener should name the intended quadrant from bass and drums alone more often than chance.

#### T71319d8a Nothing measures whether bass, piano and drums express the same feeling, and outside jazz they share no intention that could be measured

- Where: `src/midifile.cc:5112-5388`; gap, priority 0.07, severity 3.3, uncertain.
- By: Listening-test designer
- Claim: The only quantity shared by drummer, bassist and pianist is the pocket's drive u. It is computed only inside `if (jazzTime)` and mainly sets milliseconds. No document or code defines a distance between two emotional readings, so there is no way to tell whether a tender and an angry passage differ in all three players or in none.
- What is heard: A sorrowful pop ballad and an angry rock song get their difference from the file's notes and from each player's separate rules. If one player goes soft while another does not, no measurement shows it, and a change that flattens the contrast would go unnoticed.
- Suggested: First build the measure, then the cue. From PJ_PLAY_DUMP and three stems, compute per 8 bars and per player: level (dB), articulation (sounding length / gap), density (onsets a beat), onset lean (ms), spectral centroid (octaves) and share of silence. Divide each by a just-noticeable step (start with 1 dB, 10 %, 15 %, 5 ms, 0.15 octave, 5 %). The distance between two readings is the rms over the six, per player; the agreement is the mean pairwise correlation of the three players' change vectors. Then carry the planned `drive` in Direction for every style, with a second value for dark to bright, and let each player map both to level, length and colour.
- Done when: Render one neutral 16-bar bass, piano and drums loop under forced tender, sorrow, joy, anger, menace and calm. Wanted: every pair at a distance of at least 2 steps in each of the three players, agreement at least 0.5, and the listener naming the intended one of six in at least half of blind trials (chance is 17 %). Today, outside jazz, there is no setting to force, so the distance is 0.

### C. Listening to one another, stroke by stroke

Who meets whom on a hit, who leaves room, who answers.

#### T699d3607 In a piano trio the pianist never locks onto a hit: the drummer jumps ahead to meet the chord while the chord stays laid back

- Where: `src/rideplan.cc:946-951`; defect, priority 0.41, severity 3.0, confirmed. Checked again **by reading**.
- By: Pianist of the rhythm section
- Claim: planPocket sets a piano note to 'hit' (offset 0) only if two or more kOther/kLead notes sound within 25 ms of it. A trio of piano, bass and drums has no such notes, so the lock can never happen there. The drummer's own test (bandHit) does count the piano's notes. A three-note piano chord therefore pulls the snare accent, kick bomb or crash ahead of the beat while the chord keeps its lean.
- What is heard: The kicks and stabs that piano and drums should strike as one instrument come out as a small flam, roughly 12-14 ms wide, with the drums first. It happens in the piano trio, where the listener hears those two players most exposed. Without a horn, no piano chord in the file can ever be locked.
- Suggested: Let the pianist's own chord count as the band. Set hit when a kick, snare accent, crash or bomb lies within 25 ms and the piano strikes three or more notes there (its own chord), or two others as now. Use the same accent tests as the drummer (snareMed + 18, kickMed + 12, or a crash), so that ordinary comping over a feathered kick keeps its lean. Give chord and drums one common offset, for example the drummer's -2 to -5 ms, instead of 0 against -5.
- Done when: Make a gridded trio file at 140 a minute with written piano stabs doubled by crash, kick and snare accents. Compare plan.dt of the chord notes with that of the drum strokes: the difference on hits should be 3 ms or less, and comping chords without an accent should be unchanged. Then A/B the stabs by ear.

#### Te3d29f65 The gridded ride's looseness is independent white noise of 6 ms, given to the ride alone, not scaled by tempo and not reduced where the band should be together

- Where: `src/rideplan.cc:609-612`; defect, priority 0.28, severity 2.5, confirmed.
- By: Microtiming and groove scientist; Specialist of variation; Listening-test designer
- Claim: On a quantized jazz file each ride stroke gets a fresh Gaussian offset (SD 3 ms on 2 and 4, 6 ms elsewhere) with no memory. The kick, the snare and the bass get no error of their own and do not share the ride's. The size is constant in ms at every tempo, and it is not scaled by the swing depth or by the pocket's togetherness.
- What is heard: The time-keeper is the least steady player in the band. Successive ride strokes shift by 8 ms RMS against each other while kick and bass stand still, so downbeats flam at random, most noticeably in fast tunes and on the final hit. A listener hears a nervous ride, not a drummer with a time feel.
- Suggested: Split the same variance. Put about 60 % into a slow AR(1) or three-pole drift (time constants of 1, 4 and 16 bars) applied to all the drummer's strokes and, at about 0.7 of it, to the bass. Leave the rest as the ride hand's own error, with the next interval giving part of it back (lag-1 interval correlation about -0.3 to -0.5). Express the size as a share of the beat, 1 % on 2 and 4 and 1.5 % elsewhere, limited to 2 to 6 ms, and multiply it by the swing depth and the last-two-bars factor that planPocket uses.
- Done when: On a gridded quartet at 130 and 280 bpm, log the ride, kick and bass times. The ride-to-bass scatter within an 8-bar phrase falls under 3 ms SD (Pocket.md test 16 aims at 2). The ride's and the kick's deviations correlate over 0.5. The ride's own SD at 280 bpm is about half its value at 130. In the last two bars the ride is within 1 ms of the bass.

#### T706cfd3a On a band hit the bassist alone keeps the pocket lean, so the accented kick and the bass note split by up to about 17 ms

- Where: `src/rideplan.cc:954-980`; defect, priority 0.25, severity 2.3, confirmed. Checked again **by reading**.
- By: Bassist
- Claim: planPocket gathers the pianist (0 ms), the accented snare (min(D,0)-2), the kick bomb and the crash (min(D,0)-5) on or just ahead of the beat at a hit or an accented kick. The bass branch has no hit or accent test and always takes the course B, plus the manner's 'four'. In the driven state B is late while the kick bomb is early, so the two low instruments are furthest apart on the strongest strokes.
- What is heard: In a driving or shout phrase, the big accent on 1 or an ensemble hit sounds as a kick and crash followed by a separate bass note. The low end is thinner and uneven exactly where drummer and bassist should land as one. Quiet feathered strokes, which follow B, are tighter than the loud ones.
- Suggested: In the bass branch, detect a hit: bandHit(i) together with a kick, snare or crash within 25 ms, or a kick bomb on the beat within 25 to 40 ms of this bass note. There, pull the bass to the kick's planned offset, for example o = kick offset + 2 ms, still inside the bassist's 8 ms / 3 % limit. Bring the kick back to no more than 3 ms ahead of the bass when the limit binds. Leave off-beat bombs with no bass note under them as they are. Move the note's release by the same amount.
- Done when: Render a gridded quartet at 200 a minute with a shout phrase, kick accents (+15 velocity) on beat 1 with a bass note, and a three-voice band hit. Log plan.dt before noteAhead: |bass - kick| should be 3 ms or less on those beats, while the ride-to-bass spread on ordinary beats is unchanged. Then A/B the shout chorus and compare the level under 150 Hz over the first 100 ms of each accented downbeat; its stroke-to-stroke spread should fall.

#### T609d965a The drummer's limb offsets are fixed milliseconds outside the pocket's limits: they stay at endings, in straight passages and in Latin pieces, and pass the 3 % cap at fast tempi

- Where: `src/rideplan.cc:963-991`; defect, priority 0.25, severity 2.3, confirmed.
- By: Microtiming and groove scientist
- Claim: planPocket computes a togetherness factor g (0 in the last two bars, small where the swing straightens, 0.3 in a Latin piece) and a cap of 3 % of the beat, but applies them only to the courses B and D. The constants added per limb (snare comping +4 ms, snare accent -2, bass drum bomb -5, crash -5) use only kOn, and planRide's hi-hat foot adds a fixed -12 ms. None of them follows g, the cap or the tempo.
- What is heard: The hits the whole band should land as one (the last chord, breaks, unison figures) come with the kit's crash and kick ahead of everyone. At bebop tempi the foot and the bombs sit so far forward that the beat narrows and seems to rush. In a Latin jazz piece the kit's inner spread is larger than its lean against the bass, the opposite of the stated 0.3 scaling.
- Suggested: Multiply the limb constants by plan.free at the stroke's beat (it already holds g) and by clamp(len / 0.46 s, 0.5, 1.2), so 130 bpm keeps today's values. Clamp the total to the drummer's limit min(12 ms, 3 % of the beat), with the foot allowed 5 %. Pass the same beat-length scale to planRide's 12 ms foot. For a stroke where bandHit(i) is true in the last two bars or on the return after a break, set the offset to 0 for all limbs.
- Done when: On a gridded quartet at 130 and 270 bpm, log the offsets with PJ_KICK_AHEAD_MS=0 and PJ_BASS_AHEAD=0. On the final hit kick, crash, snare and bass lie within 1 ms. At 270 bpm no limb but the foot exceeds 6.7 ms, and the foot stays under 11 ms. At 130 bpm in the middle of the piece the values are as now within 0.5 ms. In a Latin piece the constants are 0.3 of today's.

#### T35e54dee A clap on the backbeat always trails the snare: the first pair of hands lands on the note and the rest after it, looser the softer it is, with no knowledge of the snare

- Where: `src/clap.cc:71-81`; improvement, priority 0.25, severity 2.3, confirmed.
- By: Session drummer of pop, rock and soul
- Claim: ClapModel::clap puts the earliest of the three people exactly on the note and delays the others. Tightness comes only from the clap key's velocity. The file player gives the clap no lead and never tells it that a snare is struck with it. A clap doubling the backbeat is therefore centred several ms behind the snare, while the project's own measurement of its two reference records shows the bursts leading and the heavy part landing on the beat.
- What is heard: In disco, soul and dance-pop with snare and clap on 2 and 4, the stack smears backwards. The crack comes first and loose hands follow, so the backbeat feels lazy and thin instead of being gathered into. A softly typed clap in an energetic chorus is also the loosest one, the reverse of the owner's stated wish (tighter when energetic).
- Suggested: In the file player, mark each key 39 that has a 38 or 40 within 35 ms (the tambourine plan's `near(snare, ...)` test does the same).
- For those claps, pass `tight` from the phrase's band level instead of the key's velocity.
- Start the clap early by the group's spread times a knob for where in the group the note falls (0 first hands, as now; 0.5 centred; 1 last hands). Try 1 in pop, capped at 18 ms, with the last person the loudest.
- Leave claps without a snare as they are.
Offer the owner 0, 0.5 and 1 by ear.
- Done when: Render key 39 with key 38 at velocities 64, 80 and 100, and take the clap's burst times from its own stem. Now: all bursts at or after the snare's onset. With the knob at 1: the first burst 5 to 18 ms before and the strongest within 2 ms of the snare. A/B/C a disco backbeat at 115 a minute with the knob at 0, 0.5 and 1.

#### T9e2a2f2b No bass player hears the snare: outside jazz the note is never released for the backbeat, and in jazz its length comes from a fixed share per piece

- Where: `src/midifile.cc:5420-5455`; gap, priority 0.25, severity 3.0, confirmed.
- By: Session drummer of pop, rock and soul; Bassist
- Claim: Nothing in the bass planning takes the snare as input to a note's length. The only backbeat-shaped lengths are BassManner.front and back, constants chosen once per piece, applied only to quarter notes in jazz time. The blues shortening is random. A gridded pop, rock, funk or soul bass line keeps the file's note-offs, so a held note rings straight through 2 and 4.
- What is heard: In a pop or soul groove with bass notes written full length, the snare on 2 and 4 lands on top of a sustained low note. The bass and drums read as two tracks: the backbeat has no air in front of it, and the bass never makes the short-long phrasing that locks it to the snare. A change of snare pattern (half time, a break, a cross-stick verse) changes nothing in the bass.
- Suggested: Add a small planner next to planBassOrn for gridded electric, pick, slap and upright parts outside jazz walking. Find the backbeats from the real strokes (keys 37 to 40 above the piece's median snare velocity on 2 and 4, or on 3 in half time). For a bass note that sounds across one and began at least a quarter beat before it, end it 30 to 60 ms before the stroke, about 10 % of a beat. Scale this by the band's onset density: full in a dense chorus, none in a sparse verse or ballad. Leave tied pedal notes of a bar or more, slurred joins and played-in parts alone. Put it behind a knob.
- Done when: On a gridded pop file at 100 a minute with half-note bass over a 2-and-4 snare, PJ_PLAY_DUMP should show bass note-offs 30 to 60 ms before each backbeat in the full chorus and unchanged in the sparse verse. With the snare moved to beat 3 the releases should move with it. A/B by ear: the backbeat is clearer at the same snare level.

#### Te8a99812 The planned piano pedal hears neither the bassist nor the ride: comping over another player's walking bass is pedalled by harmony

- Where: `src/midifile.cc:1330-1356`; defect, priority 0.24, severity 3.0, confirmed.
- By: Pianist of the rhythm section
- Claim: planPianists passes planPedal only the notes of the piano's own channel. The 'rhythmical, dry' reading needs four or more low notes (below G3) in that same part. In a trio the walking line is the bassist's, so rootless comping above G3 fails the test and falls to kHarmony, with the pedal down through the ride and the walking line. No argument carries the ride's density, the bass or jazz time.
- What is heard: In a trio lead sheet or a -pianist rendering, the comping rings through its rests into the cymbal's wash and over the bass line. The short stabs and the swing's air are lost, which is what the owner ruled out for a walking bass. The rule holds when the pianist walks and fails when a bassist does.
- Suggested: Give planPedal two per-section inputs that already exist by the time it is called: whether the band's bass walks (bassChannel with the walking test, or the beats played as in planPocket) and the ride or hat strokes a beat (keys 51, 59, 42). Where the bass plays on 60 % or more of the beats, or the time cymbal has 1.3 strokes a beat or more, at 75 a minute and up, treat the section as kRhythmic: dry, with only the long chords touched. Leave ballads and sections without drums and bass as they are.
- Done when: Render the case above with -pianist and PJ_PIANIST_LOG=1. The summary should read 'rhythmical' instead of 'by harmony', the pedal-down share should fall below about 15 % in the walking choruses, and it should stay as before in a rubato introduction for piano alone. In PJ_PLAY_DUMP, no pedal span should cover a chord cut by PJ_COMP_CUT.

#### T8cb9dc6d In a swung file, beats written in triplets stay at 2:1 while the straight-written ones follow the tempo's ratio, so ride and bass skip notes split by about 23 ms

- Where: `src/midifile.cc:4787-4794`; defect, priority 0.19, severity 2.7, confirmed.
- By: Microtiming and groove scientist
- Claim: The swing leaves any (channel, beat) that has a note at 1/3 or 2/3 and none at 1/2 exactly where it is written, at 2.0:1. Other channels, and other beats of the same channel, are warped to drummerSwing(bpm). The code treats 'written in triplets' as 'already swung', but the target ratio is only 2.0 near 155 bpm. A file written wholly in triplets is never adapted to its tempo at all.
- What is heard: The two players who should share one swing flam on the skip note, and the sign of the flam changes with the tempo. Within one drum part the ratio jumps from beat to beat as the notation changes. In fast triplet-written jazz the ride keeps a hard 2:1 (at 240 bpm a skip of 83 ms) where the project's own curve asks for about 1.3:1, so the time sounds stiff and clipped.
- Suggested: For the rhythm section, map a triplet beat that has a note at 2/3 but none at 1/3 or 1/2 by a piecewise-linear warp that sends 2/3 to r/(1+r), with r = 1 + (drummerSwing - 1) * xRh[q], for note-ons and offs alike. Keep true triplets (a note at 1/3) as written. Use the same map in jazz files written wholly in triplets on a grid, and fill swingDepth there too, so that planSnareGhosts and planBassChoices take the same ratio instead of their fixed 2.0.
- Done when: Use a test file with the ride written at 2/3 and the bass off-beats at 1/2, at 100, 160 and 220 bpm, with PJ_POCKET=0 and PJ_RIDE_PLAN=0. The ride's skip and the bass's off-beat lie within 2 ms, and both ratios are within 0.05 of drummerSwing times the depth. No note ends before it begins. A beat with a full triplet is unmoved.

#### T7c98c5f5 The drummer adds snare ghosts of his own in a bass solo, because planSnareGhosts reads only sung notes and not the bass-solo cue

- Where: `src/rideplan.cc:1262-1284`; defect, priority 0.18, severity 2.0, confirmed.
- By: Chamber musician
- Claim: planSnareGhosts adds about 4 or 8 ghost strokes per 8 bars and holds back only for sung notes, nearby snare strokes and chords of 3 or more notes. In a bass solo the pianist lays out, so fewer places are refused and the bass player gets as many added snare strokes as an ensemble chorus, or more. The program has already marked those bars as kTapHush.
- What is heard: The quietest soloist in the band gets extra snare chatter on the middle triplet, exactly where the drummer should thin out. The same drummer's brush taps do thin there, so with sticks he listens less than with brushes.
- Suggested: Pass the kTapHush spans, converted from beats to seconds, into planSnareGhosts beside `sung`, and refuse candidates inside them. Optionally move two of the ghosts saved into the first bar after the solo, as the band's return.
- Done when: On a jazz file whose log reports "N bars of bass solo", list the added key-38 strokes: none may fall inside a kTapHush span, and the counts elsewhere should stay the same or within the random draw.

#### T6c1dd8ef The pocket's printed verdict is its own plan sampled at one beat per phrase; the asynchrony actually played is never measured, and for kick against bass not at all

- Where: `src/rideplan.cc:885-889`; gap, priority 0.15, severity 2.3, confirmed.
- By: Listening-test designer
- Claim: The letters w, d, C, y, i and = that report who is ahead come from the planned offsets at the middle beat of each 8 bars, not from the onsets of the finished performance. The ride's own jitter, each limb's extra offset and the later per-instrument advance are not in them. The low-band check that Groove.md puts first, kick against bass stroke by stroke, has no recorded result.
- What is heard: A change that breaks the togetherness (a sign error, a double shift, a limb moved twice) leaves the printed letters the same and looks fine. On pieces where kick and bass share a note, uneven downbeats of several dB can go unnoticed, in pop as much as in jazz.
- Suggested: Write the statistic from the final events, in every style with drums and bass. For each 8 bars and each pair (ride-bass, kick-bass, snare-ride, foot-ride, piano-ride), give the median and sd of onset differences for strokes on the same beat, both before the advance (as meant to be heard) and after it (as sounded). Name the phrase from those medians, and print a warning where they contradict the plan. Beside it, compute from the kick and bass stems the level under 150 Hz in the 100 ms after each shared downbeat.
- Done when: On a test file with a deliberate extra 8 ms on the ride after planPocket, the printed letters must change; today they do not. Targets on a gridded pop file and a jazz file: kick-bass sd under 3 ms within 8 bars where they share a pitch class, low-band level sd over shared downbeats under 1.5 dB at equal velocities, and no pair's median over 20 ms.

#### T57c8d5d5 When the bassist leaves out a quarter, the choice ignores the drums and the drummer is not told, so the hole is neither protected nor answered

- Where: `src/rideplan.cc:1083-1104`; gap, priority 0.11, severity 2.0, confirmed.
- By: Bassist
- Claim: planBassChoices picks the quarter to omit on 2 or 4 by a random score, with no view of the kick, snare or a fill. The omission is applied as skip and no later drum planner receives it as an event. The feathered kick written on that beat still plays alone, and nothing answers the space.
- What is heard: In a gridded walking piece with four feathered quarters, a soft kick is exposed on its own where the bass breathes, which sounds like a dropped bass note. If a snare accent or tom fill happens to fall there, the support disappears just when the drummer leans on it. The best moment for a small bass-and-drums exchange, the bass leaving a hole and the drummer placing a soft answer or leaving it open, never happens on purpose.
- Suggested: Pass planBassChoices the kick, snare and tom strokes. Exclude quarters within half a beat of a kick bomb, a snare accent or a tom fill. Then hand the list of omitted beats to the drum side. On each one, drop or soften by 6 dB a feathered kick, and in about half of them give planSnareGhosts a +0.5 score on the middle partial just after the hole, leaving the other half open. Add no ghost under a singer, as now.
- Done when: On a gridded walking quartet with four feathered kicks a bar, list the omitted bass beats. None should lie within half a beat of a snare accent, kick bomb or tom fill. No unsoftened feathered kick should sound on them, and 40 to 60 % should be followed by a ghost within a beat. A/B an 8-bar phrase containing one omission.

### D. Form: preparing what comes

The whole piece is known beforehand, yet the drummer mostly reacts, and counts eight bars from the file's start.

#### Tafcc1e74 The jazz ride builds into every eighth bar whatever follows, and follows the band a bar late, so it swells into a soloist's quiet entry

- Where: `src/rideplan.cc:474-598`; defect, priority 0.42, severity 3.0, confirmed. Checked again **by reading**.
- By: Jazz drummer of the big band and the trio; Chamber musician
- Claim: On a flat ride, bar 8 of every eight always crescendos by 1 dB and the next downbeat gets +1.5 dB, with no look at the level of the phrase to come. The ride's following of the band uses only the bar already played, so it comes down after a soloist has entered and up after a shout has begun.
- What is heard: The soloist's first bar is covered by a ride still at the shout's level, after a crescendo that promised something louder. Going into a shout, the cymbal arrives a bar after the brass. The drummer seems not to have read the chart.
- Suggested: In planRide compute R = clamp((mean velocity of the next 4 bars - last 4 bars) / 10, -1, 1), as planPocket does, at each 8-bar border. Scale the bar-8 build by R: up to +2 dB for R = 1, +0.5 dB for R = 0, and a fall of 1.5 dB across the bar for R = -1. Drop the +1.5 dB on the top when R < -0.3. At a border with |R| > 0.5, let `bandAt` read the bar to come from beat 3 of the last bar on. Leave played-in accents as they are.
- Done when: Test file: flat ride, 8 bars at velocity 105, 8 at 65, 8 at 105. Print the planned ride dB by beat. Into the quiet eight, the last two beats fall and the first downbeat is within 1 dB of that phrase's mean. Into the loud eight, the last bar rises 1.5-2 dB and the downbeat is already at the new level. A/B the same borders.

#### Taaba3177 The drummer hears a shouting big band only through GM 61: one written on trumpets, trombones and saxes gets brushes and no lean-in

- Where: `src/midifile.cc:2423-2429`; gap, priority 0.30, severity 3.3, confirmed.
- By: Jazz drummer of the big band and the trio
- Claim: Whether the band shouts is judged from program 61 notes alone. A jazz band with piano and upright bass whose brass is written on programs 56, 57 and 59 and whose saxes are on 64-67 never sets `shouts`, however loud. On a default kit its drummer therefore gets the brushed snare, neither the 1.3 dB nor the 2 dB lift, and no shout spans.
- What is heard: A sequenced big-band chart with one channel per horn, a common way to write one, has a trio drummer swishing brushes under tutti brass. The shout chorus gets no sticks and no lift, though the owner approved the sticks for exactly this band.
- Suggested: Extend the test to horn tuttis. Count onsets where three or more channels on programs 56-71 begin within 30 ms, and the share of them at velocity 100 or over. Set `shouts` with the same rule (at least 4 loud, a tenth or more) when the file has at least four horn channels or a GM 61 part. Record those tutti spans in the same (from, to) form and let line 13273 read them beside bplan->shouts. A quintet with two or three horns keeps its brushes.
- Done when: Take one arrangement twice, with the horns on GM 61 and split over 56, 57, 65 and 66 at the same velocities. Both logs say 'a big band that shouts: the drummer with sticks', and the drum stem rises 2 dB in the same bars. A quintet with trumpet and tenor at velocity 110 still gets the brushed snare.

#### T8bdb122e Every form mark of the rhythm section is counted in 8 and 32 bars from the file's first bar, so an intro, a pickup or a 12-bar blues puts the lifts in mid-phrase

- Where: `src/rideplan.cc:589-597`; defect, priority 0.29, severity 3.2, confirmed.
- By: Jazz drummer of the big band and the trio; Composer and arranger
- Claim: The drummer's growth into the phrase top, the accents on bars 1 and 5, the groove changes, the pocket's phrases and the drummer's float before a chorus top all use bar index modulo 8 or 32 from bar 0. The director finds the melody's phrases for every piece in dir.phrases, but the rhythm section never uses them for these marks.
- What is heard: With a 4-bar intro, the drummer grows through bar 4 of each 8-bar phrase and accents its fifth bar, while the real top gets the smaller mark. In a 12-bar blues the marks fall on a different bar of each chorus. The float is the most exposed: from bar 64 of a blues (the fifth bar of the sixth chorus) the whole band can straighten for two bars and then land up to 140 ms late in the middle of a chorus. The drums then point to a form the tune does not have.
- Suggested: Find one form offset and period per piece and pass them where 8 * bpb and top += 32 are used. For the offset, choose the o in 0..7 bars for which the most dir.phrases starts fall within one beat of o + 8k (a pickup goes to its bar line). For the period, choose 12, 16 or 32 bars by where the bass line's pitch classes on beats 1 and 3 repeat best. Keep bar 0 and 8 bars when the best offset wins by less than 20 %. Without a clear period, play no float.
- Done when: Use a flat 32-bar AABA file, and the same file with a 4-bar vamp in front. The ride's level by bar must be the same, shifted by four bars, and the groove letters must change on the sections. In a 12-bar blues of ten choruses at least, every float must resolve on bar 1 of a chorus.

#### T49a94b54 A detected tom fill is shaped in time only: a fill typed at one velocity has no crescendo or landing accent, and outside jazz it is not shaped at all

- Where: `src/rideplan.cc:993-1004`; gap, priority 0.24, severity 3.0, confirmed.
- By: Specialist of dynamics and accents
- Claim: planPocket finds fills (three toms or more, under 0.4 s apart) and knows whether the band drives, but it only adds up to 8 ms of rush or drag. Nothing in the drum planning changes a fill's velocities, so a flat fill stays flat from first stroke to last. The planner runs only for jazz time, and the fill excludes snare strokes.
- What is heard: The listener hears a machine-typed run of equal strokes where a drummer leans into the next section. The fill does not grow, its strokes keep one colour, and the crash on beat 1 arrives without being prepared, so the form is announced less clearly.
- Suggested: Take the fill finder out of planPocket so it runs for every kit piece, and count snare strokes (38, 40) in the run. Where a fill's velocities span 6 or less, add a level course in dB and turn it into velocity by 10^(dB/33.3): from -4 dB at the first stroke to +1 dB at the last when the band's next four bars are as loud or louder, and 0 to -4 dB when they are softer (the pocket's R already measures this). Add +1.5 dB on strokes on the beat and -1.5 dB between. Files with their own dynamics get none or 40 %, as the iqa' lean does. Because it acts on velocity, the stick speed and colour follow.
- Done when: Print the fills found and their velocities for the case above: strokes rise by 5 +-1 dB in level into a louder section and fall into a softer one, and the last strokes' energy share over 2 kHz exceeds the first's on the same tom. A fill written 70 to 115 stays within 1 velocity step. A/B the bar before a chorus.

#### Tab3f7e62 Brass shout figures are known in advance, yet nobody sets them up or kicks them: the drummer only gets a 2 dB fader lift

- Where: `src/midifile.cc:13265-13276`; gap, priority 0.19, severity 2.6, confirmed. Checked again **by reading**.
- By: Jazz drummer of the big band and the trio; Chamber musician
- Claim: The plan holds the start and end of every big-band brass shout (BrassPlan::shouts) before playback. Its only use for the drummer is a smoothed gain on the whole drum channel. No setup stroke, fill, kick, crash or accent is placed for a figure anywhere in the program. The only setup figure it ever adds is the one before the final note.
- What is heard: In a big-band file with a time-only or sparse drum part, the brass enters cold after a rest. The listener hears the same ride 2 dB louder, not a drummer pointing at the figure and landing under it.
- Suggested: Compute the shouts before the drum plans and merge onsets less than 1 beat apart into figures. For a figure whose first onset follows at least 2 beats of brass rest, look at the file's snare, tom and kick strokes in the 1.5 beats before it.

- If there are none, add a short setup on the swung grid. For a figure on the beat, use 2-3 snare strokes in the last beat, velocity rising by about 9 a stroke as the ending triplet does. For an off-beat figure, use one snare or kick stroke on the beat just before it.
- Under the figure's first and last onsets, add a kick at about the brass velocity minus 15 if none is within 40 ms, or raise the file's own coincident kick or snare by 2-3 dB.
- Set up at most one figure in four bars, with none under a solo phrase (BrassHint::solo). Put it behind one knob; 0 leaves the part as written.
- Done when: Use a test file with piano, upright bass, GM 61 and a flat ride, with brass hits at velocity 110 on beat 1 and on the 'and' of 4 after two-bar rests. The log lists the figures set up, and the drum stem shows new onsets in the 1.5 beats before each and a kick within 40 ms of the hit. A file that already writes a fill there is unchanged. A/B the shout chorus.

#### T3e3a02b3 Nobody in the rhythm section knows that a section has come back: the second and last choruses are planned like the first

- Where: `src/director.cc:788-880`; gap, priority 0.16, severity 3.0, confirmed.
- By: Composer and arranger
- Claim: The director finds a section said again only when it follows at once. It uses the finding only for level and colour in Baroque pieces, and it does not pass it to any player. A verse or chorus that returns later is not found at all. The drums, bass and piano therefore have no cue for which time a section is played, and nothing holds the fullest playing back for the last chorus.
- What is heard: In a sequenced song whose choruses are copies, the drummer, bassist and pianist play the last chorus with the same strokes, weight and touch as the first, apart from small random scatter. The listener is not told that this is the last time. A shout also comes wherever the loudest 8 bars first occur, so the band can peak in the first chorus and have nothing left.
- Suggested: Build only the first step of Director.md part C. Compare 8-bar blocks at any distance, using the melody's bsig and the bass's pitch classes, and store in Direction, per block, a letter, which return it is and of how many. Let it move existing quantities only: the Groove lean by +0.3 for each return of the fullest letter, reaching the full 's' value only at its last return, and the pop hat wash from 0.7 to 1.0 of PJ_HH_HALF_WASH over the returns. Give the same share to the pocket's drive (+0.15 at the last return) and the comping's cut length. Where the file itself has already added parts or drum strokes in the return, halve it. After the last return, let go, as the owner approved for endings.
- Done when: Print the letters for a verse and chorus file with three identical choruses, e.g. "A B A B C B". Measured on the drum stem, the third chorus's closed hi-hat or ride should be 1-2 dB fuller than the first's, with the second between them, while the written notes stay the same. A/B chorus 1 against chorus 3 for whether the last one is recognised.

#### T8456a469 Snare ghosts and left-out ride skips are placed by coin toss, so they never form a figure and never mark the fourth or eighth bar

- Where: `src/rideplan.cc:1276-1284`; improvement, priority 0.15, severity 2.3, confirmed.
- By: Specialist of variation
- Claim: planSnareGhosts picks its 4 or 8 ghosts per 8 bars by sorting candidate beats on a random number plus a bonus for beats 1 and 3. planRide drops the skip in a bar by an independent 10 % draw. Neither looks at the bar's place in the phrase, at what was played in the bars before, or at a fill or soloist to answer.
- What is heard: The listener gets scattered ghost taps with no motif: two may crowd into one bar and none fall in the next three. The approach to a new eight bars has no more conversation than its middle. The variation is audible but says nothing about form.
- Suggested: Per 8-bar phrase, draw a one- or two-bar ghost cell (one or two places, seeded by the phrase). Play it in bars 1-2, repeat it in 3, vary it by one stroke in 4, return to it in 5-6, and thicken it in 7-8 toward the top. Keep the present exclusions and totals (8 in the pocket, 4 grounded or in a shout). Move a ghost toward the gap after a soloist's phrase end where one falls within a beat. Tie the dropped skip to the phrase: more likely in bar 4 or 8 before beat 1 or beside a ghost, rare in bars 1-2, never two bars running.
- Done when: Print the ghosts by bar for a 32-bar flat jazz file. Today the positions in bars 1-2 and 3 of a phrase match only by chance. Afterwards at least two of every three phrases should repeat their cell in bar 3 or 5, and bars 7-8 should hold more ghosts than bars 1-2. A/B with the ghosts raised 6 dB so the figure can be judged.

### E. The drummer's hands, feet and dynamics

Two hands, two feet, and strokes that differ in more than level.

#### Tb5855ca3 A played-in ride crescendo or fade within eight bars is flattened to under a third, then steps at the 8-bar line

- Where: `src/rideplan.cc:615-622`; defect, priority 0.51, severity 3.3, confirmed.
- By: Cymbalist
- Claim: When planRide straightens a played-in jazz ride, it measures each stroke against one median level for its whole 8-bar phrase. It keeps 0.35 of the difference, at most 2 dB downwards. A slow build or fade across the phrase is therefore treated like stroke-to-stroke unevenness and mostly removed, and the level steps where the next phrase's median takes over.
- What is heard: In played-in trio files the drummer's own build under a solo, and the ride falling away for a bass solo or the last A, are largely lost. The wash neither gathers nor clears across the phrase; the change arrives as a step at the bar line.
- Suggested: Replace the constant phraseBase with a slow course of the beats' level: for example a running median or Gaussian over about 2 bars (sd 4 beats), interpolated by beat. Keep the present 0.35 / 0.67 / -2 dB rules on the remainder only. The 2-and-4 lean and the skip's -6 dB stay as they are.
- Done when: Run planRide on a synthetic unquantized swing ride rising from velocity 50 to 110 over 8 bars, then holding 110. The planned beat level should rise at least 80 % of the file's dB span, with no step over 1 dB beyond the file's own at bar 9. On a level ride with random +-10 velocity, the stroke scatter should stay as now.

#### T2e694f6e Repeated taiko strokes land on up to ten separate heads, so a roll never meets the head it left moving

- Where: `src/modalinst.cc:2595-2608`; defect, priority 0.41, severity 3.0, confirmed.
- By: Physicist of membranes, plates and shells
- Claim: Every taiko stroke, even on the same key, is given the quietest vibrator of a pool of ten. The bachi therefore never strikes a skin that is still swinging: a roll is a sum of independent drums, with no memory of the previous stroke in contact force, damping or tension.
- What is heard: In taiko ostinatos, rolls and crescendos, equal strokes come out as copies of one stroke laid over each other. The listener misses the uneven, choked and boosted strokes of one skin being hit while it moves, and hears a smooth pile of low boom, several drums at once, that blurs the pulse the band leans on.
- Suggested: Extend the `own` search to kTaiko: the same key strikes the same vibrator again with its motion kept, and other keys still use nextInPool(). Skip setVib for an owned head, or change only its radiation, so nothing jumps; still set damp(). Keep the ka (rim) stroke's separate definition from replacing a ringing don. Put it behind a knob in the style of PJ_TINKLE_SAME, e.g. PJ_TAIKO_SAME (1; 0 as before). Re-check glideRef on a roll, because the stretch will now see the summed swing.
- Done when: Render one key at velocity 100, 8 strokes/s for 2 s, with the knob at 0 and 1. With 1, moving the second stroke by a quarter and a half period of the lowest mode changes its low-mode level by phase, and the roll's low band differs from the sum of single strokes shifted in time; with 0 it equals that sum. A single stroke from rest is unchanged. A/B the roll by ear.

#### Ta9ff9078 No hi-hat foot on 2 and 4 when a jazz file has a ride but no pedal notes

- Where: `src/rideplan.cc:627-633`; gap, priority 0.41, severity 3.0, confirmed.
- By: Cymbalist
- Claim: The jazz drummer shapes the hi-hat foot only where the file already wrote key 44. In a swing file with a ride and no hat, nobody plays the foot on 2 and 4, although the project's plan specifies it and other missing parts (snare ghosts, bass skips, the pianist's foot) are supplied.
- What is heard: The ride's wash runs without the dry chick that divides it, so the swing has no backbeat and the metal section is one cymbal rather than two answering each other. The bass's and pianist's lean against 2 and 4 has nothing to be heard against.
- Suggested: In jazz time with an even bar, for each 8-bar phrase with the ride keeping time and no 42/44/46, add key 44 on beats 2 and 4. Use the ride plan's level minus 4 dB, 10-12 ms ahead, with the existing groove terms (+1 dB shout, -1.6 dB grounded) and the band following. Leave it out in stops, the last bar, Latin or straight pieces, and take it about 3 dB lower under a singer. Give it a knob, and add the strokes before planFoot so the pianist's foot sees them.
- Done when: Render jazzy.mid with the knob on and off. With it on, the hi-hat channel should have a chick on 2 and 4 of every ride-kept bar, 8-14 ms before the ride, about 4 dB under it. Files that already have 44 should be unchanged. Judge by A/B listening over one chorus.

#### Tf2937e35 The hi-hat's accent stroke is triggered on calibrated velocities: a written 90-to-110 accent misses it, while a chance 76-to-84 difference fires it

- Where: `src/hihatinst.cc:92-102`; defect, priority 0.41, severity 3.0, confirmed.
- By: Specialist of dynamics and accents
- Claim: HiHatPlayer calls a stroke an accent when its velocity is 12 over the running median. The velocity it sees has already gone through drumVelocity, whose slope for the closed hat varies from about 0.6 to nearly 2 stroke steps per file step. The threshold therefore means over 20 written steps in a loud pattern and under 8 in a medium one.
- What is heard: In a driving rock groove with taps at 90 and beats at 110, the shoulder-on-the-edge accent chosen for rock never sounds, and the accent is only a slightly louder tip. In a moderate groove, ordinary hand variation of 8 steps flips single strokes to the shoulder. Accent colour thus appears where none was written and is missing where it was.
- Suggested: Decide the accent on the written velocity. Pass the file's velocity beside the calibrated stroke, as footNext passes the foot, and keep the median history in written velocities. Better, compare in dB: accent when 33.3*log10(v/median) is at least 2.5 dB, which is about 90 to 107 and 64 to 76. Keep the calibrated velocity for the stick speed. The ride's `kMed + 15` in src/cymbal.cc:1004 has the same fault and can take the same measure.
- Done when: Log the stroke type for sixteenths on key 42 with one accent in four, in a rock piece. Taps/accents of 90/110 and 60/74 give the shoulder on every accent; 76/84 and 90/97 give none. A/B the 90/110 bar: the accents' share of energy over 6 kHz stands out from the taps.

#### Ta425bb2c The planned ride keeps the same 6 dB skip, 1 dB lean and full skip density at any tempo, so an up-tempo ride asks one wrist for a full accent contour every 100 ms

- Where: `src/rideplan.cc:592-608`; gap, priority 0.41, severity 3.0, confirmed.
- By: Biomechanist of the drummer's body
- Claim: For a flat ride part, planRide sets each stroke's level from its place in the bar, the groove and the band's level only. Tempo changes when the skip falls, but never how deep it is, how large the 2-and-4 lean is, or how many skips are played. The 'quarters' way for 260 bpm and up in Hihat.md 3.2 has no code.
- What is heard: Fast swing sounds like a medium-tempo pattern sped up. The ride hops between loud and soft where a drummer's line flattens into an even, light stream or thins to quarters, so tempo does not change the touch and long fast choruses sound mechanical.
- Suggested: In planRide take bpm = 60 / lenAt(n.t). Scale kSkip by a smooth factor: 1 up to 140 bpm, about 0.5 at 220 and 0.35 at 280 (6, 3 and 2 dB). Shrink the per-beat lean likewise to about 0.6 at 280. Raise the chance of leaving out the skip from 0.1 at 200 bpm to 0.6 at 280, drawn per bar and avoiding a phrase's last bar. Apply the same depth in the played-in branch at line 620. The endpoints are estimates to settle by ear; put them behind one knob.
- Done when: Render one flat-velocity ride pattern at 120, 180, 220 and 280 bpm and measure the median beat-minus-skip level: about 6 dB at 120, about 3 dB at 220, about 2 dB at 280. Count skips per bar: about 1.8 at 180, under 1 at 280. A/B a 260-280 bpm chorus with the knob off and on.

#### T94bad004 Strokes the program adds never ask whether a hand is free: the marked final note can need three hands, and ghosts can land on a tom stroke

- Where: `src/midifile.cc:2820-2838`; defect, priority 0.25, severity 2.3, confirmed.
- By: Biomechanist of the drummer's body
- Claim: In a jazz-band or brush piece whose drummer plays only a ride, hat or tom on the final note, the ending adds a snare and a crash on top of it. That makes three simultaneous hand strokes. The snare-ghost planner likewise checks only other snare strokes, not toms or crashes.
- What is heard: The last sound of the piece, where the listener attends most closely, is a stack no single drummer can strike, with a stray ride ping or doubled snare in it. Mid-tune, a tom answer is blurred by a snare tap from the same hand.
- Suggested: At the ending, gather the hand keys within 30 ms of `final`. With one present, keep two hands in all: turn a ride or hat into the crash, or keep a tom and add only the crash, then add the kick. In planSnareGhosts also collect toms (41, 43, 45, 47, 48, 50) and crashes (49, 52, 55, 57), and reject a candidate with one of them within 0.3 of a beat.
- Done when: Test file A: piano, upright bass and ride, with ride alone on the last chord. After planning, at most two hand keys (anything but 35, 36, 44) lie within 30 ms of the final note. Test file B: swing at 140 bpm with ride on the beats and key 47 on some middle partials: no added 38 within 0.3 beat of a 47.

#### Tedb3bf98 A cymbal swell written as fast repeated strokes is played as a string of stick crashes, not a mallet roll

- Where: `src/cymbal.cc:1054-1058`; gap, priority 0.24, severity 3.0, confirmed.
- By: Cymbalist
- Claim: No planner or player recognises a cymbal roll written out as fast repeated notes on a crash (49, 57). Every stroke is a separate stick blow, switching from the tip to the shoulder on the edge at velocity 48. The project's alternating two-mallet roll exists only for the suspended cymbal under held keys 58/83.
- What is heard: The commonest General MIDI way to write a cymbal swell into a chorus or a held chord sounds like rapid stick crashes. The listener loses the soft rise that prepares the downbeat, and with it much of the awe or tenderness a drummer has in a ballad.
- Suggested: Add a small pre-pass beside planHats. On 49/57 (also 55, and 51/59 outside a time pattern), mark a run of 6 or more strokes with gaps under 0.13 s as a roll. Send a per-stroke flag, as Event::hat does, so the crash plays `mallet(...)` with the suspended cymbal's 0.032 kg / 3e6 yarn mallet at about 0.80 R, alternating sides by pi. Keep the file's velocities smoothed over about 4 strokes, and set the top at the next downbeat or band accent within a beat. Leave the target's own crash to the stick.
- Done when: Render 32nds on key 49, velocity 20 to 110 over two beats at 70 bpm, then a crash on the downbeat. The 10 ms envelope before the downbeat should rise without separate stroke peaks over about 3 dB, the spectral centroid should rise without a jump at velocity 48, and the maximum should fall within 30 ms of the downbeat. A/B against the present render.

#### Tedf1fe70 Hot-file scaling works per channel, so the hi-hat's note count decides how hard the snare and crash are hit and lowers the kit against the band

- Where: `src/midifile.cc:2332-2351`; defect, priority 0.24, severity 3.0, confirmed.
- By: Specialist of dynamics and accents
- Claim: With PJ_PLAY_VELMEDIAN_PERCH (default 1) every channel whose median velocity is over 96 is scaled down by its own factor. On the drum channel the median is mostly the hats' and other timekeeping strokes, so hats written hot pull the backbeat, bombs and crashes far below the drummer's fortissimo stroke. Channels that are not hot keep their level, so the kit drops against them.
- What is heard: In loud rock, metal and dance files, just those with hot drums, the backbeat, fill tops and crashes never reach the hard-stroke colour (wire rattle, crash bloom, tom click). The kit also sits 3-4 dB further back against the bass and guitars than the file wrote. How hard the snare is struck depends on how the hats were typed.
- Suggested: For channel 9, take the median per voice group (hats and ride; kick; snare; toms; crashes) and bend only the group that is flat and hot. Keep the strokes that stand over the channel's median at their written velocity: v' = 96/m*v up to the median, then linear from 96 to 127 for written m .. 127. Give the kit's lost level back as one player's gain of -33.3*log10(sc) dB relative to the unscaled channels, or use the factor of the whole file as before for the balance.
- Done when: Render the case above with hats at 120 and with hats at 90: the snare's logged stroke velocity differs by no more than 3, and its centroid in the first 50 ms by no more than 5 %. The kit-to-bass loudness difference changes by less than 1 dB between PJ_PLAY_VELMEDIAN=1000 and the default.

#### T1ebd646b Every taiko don is struck at the same place, so centre and off-centre strokes have one mode balance

- Where: `src/modalinst.cc:2681-2723`; gap, priority 0.19, severity 2.7, confirmed.
- By: Physicist of membranes, plates and shells
- Claim: The taiko's strike position does not exist as a quantity: the excitation shares of the head's modes are one constant table for every don, at any velocity and at any point of a phrase.
- What is heard: A soloist's phrase has no difference between the deep, round centre stroke on an accent and the leaner, more pitched stroke a hand's width out. Repeated dons differ only in loudness and contact, so a long taiko pattern sounds sampled.
- Suggested: Give each don a radius r/R and scale the exc of each (m,n) mode by J_m(j_mn r/R) relative to the present table's place, leaving rad alone. Accents go near the centre (r/R about 0.03-0.05), ordinary strokes to about 0.10-0.15 and soft filling strokes to about 0.2, with a slow wander of +-0.03 over a phrase. Use the existing velocity and accent information, and put the range behind one knob where 0 restores today's table.
- Done when: Render dons at equal velocity with r/R 0.03 and 0.15: the (1,1) line relative to (0,1) should rise by about 12 dB or more, as J_1 predicts, with the (0,1) level nearly unchanged. Then A/B an eight-bar pattern with accents, knob on and off.

#### T48cb440c The surdo mallet lands at a random angle all round the head on every stroke

- Where: `src/surdo.cc:125-128`; defect, priority 0.18, severity 2.0, confirmed.
- By: Physicist of membranes, plates and shells
- Claim: Each surdo stroke draws its angle uniformly over the full circle at about 0.3 R, so consecutive strokes can fall on opposite sides of the drum. A player keeps the mallet in one area a few centimetres wide.
- What is heard: In a samba pattern of even strokes, the overtone just above the boom jumps from side to side and changes strength at random. The surdo sounds as if a different spot, or a different player, were used on every beat, which weakens the steady pulse the band stands on.
- Suggested: Hold a home angle, for example -0.6 rad as on the toms, with a scatter of about +-0.15 rad and r = 0.3 +-0.05. If more life is wanted, add a slow wander over a phrase as CymbalPlayer::bowPlace does, not a fresh draw per stroke.
- Done when: Render 20 well-separated strokes on key 87 at velocity 90. In the 95-125 Hz band of the side signal, the sign relative to the mid's attack should stay the same and the level spread should be clearly smaller than today's; the 62 Hz mode's level is unchanged within 0.5 dB.

#### T2ea9a815 No plan of the drummer's two hands across the kit: the snare guesses its hand from its own last stroke, so its 'right' hand plays while the right is on the ride, and hand choice flips at 200 ms

- Where: `src/sticksnare.cc:346-357`; gap, priority 0.16, severity 2.2, confirmed.
- By: Session drummer of pop, rock and soul; Biomechanist of the drummer's body
- Claim: Each kit instrument chooses its hand alone. The stick snare uses the left if 0.2 s have passed since its own last stroke, else the other hand. It does not know what the ride, hat or toms are doing. The hand changes only the strike angle, never speed or evenness, and the hi-hat has no hand at all.
- What is heard: Comping under the ride moves to the other side of the head as if a third hand had entered. Slow snare sixteenths are all one hand, and quick runs alternate between two hands of identical strength. The small regular unevenness that tells a listener a person is playing hand to hand is missing.
- Suggested: Add one pass over the drum events after the timing plans that tags each stroke R or L. Feet are 35, 36 and 44. While 42, 46, 51, 53 or 59 keeps time (a stroke within one beat either side), the right hand is taken at those strokes and the snare and toms go left. In runs with no timekeeper, alternate from the right on the beat. Allow a double when a crossing would be needed. Pass the hand with the event as the `hat` field is, and let the snare, toms and hat read it. Give the left about 0.5 to 1 dB less speed and 1 to 2 ms more timing spread (sizes by ear). Without a tag (live playing), keep the present rule.
- Done when: Print the hands for three test bars. Triplet comping under a ride at 140 bpm: every snare stroke L. Snare sixteenths alone at 72 and at 76 bpm: both R L R L. Snare, two rack toms and floor tom in sixteenths: alternation unbroken across drums. In the render of equal-velocity sixteenths the even strokes average 0.5 to 1 dB under the odd ones.

#### Td9997e56 The held studio kick keeps its hard-stroke pitch rise through the whole note value instead of falling to its note

- Where: `src/kicklength.cc:166-172`; defect, priority 0.15, severity 2.3, confirmed.
- By: Physicist of membranes, plates and shells
- Claim: While the magical hand holds the acoustic studio kick, the loss of modes under 150 Hz is set to zero. The tension rise follows the modes' energy, so it no longer relaxes: the kick stays sharp by a velocity-dependent amount until the 12 ms drop, and its pitch fall is frozen.
- What is heard: In pop and rock grooves of 16 or more kicks, the hard kick loses its downward 'dooom'. It becomes a steady tone sharp of its tuned note, and a different steady pitch for each velocity, so accents read as another note against the bass rather than as a harder blow.
- Suggested: Keep the flat level and let only the stretch relax: during the hold multiply the stretch term of both heads by exp(-2 alpha t), with alpha the drum's own unheld amplitude loss rate already in handAlpha_. Return the factor to 1 at the next stroke with a short ease (about 2 ms, like PJ_KICK_JOINMS) so the tension does not step on a head still sounding. Drive it from KickHand::step beside xLow.
- Done when: Studio kick at velocity 120 with a 150 ms hold: track the fundamental at 30 ms and 120 ms. Today the two should be nearly equal; after the change the fall should match the same drum with PJ_KICK_LEN=0 within about 10 cents, while the low band's level through the hold stays within 0.5 dB of today's. A soft stroke (velocity 40) is practically unchanged.

#### T6c69940c Tom fills have no path round the kit: the jazz fill's timing is a sine of elapsed time blind to which drum comes next, and other styles get none

- Where: `src/rideplan.cc:993-1004`; improvement, priority 0.11, severity 2.0, confirmed.
- By: Biomechanist of the drummer's body
- Claim: A fill's strokes are displaced by a half-sine over the fill's duration, the same whether the hands stay on one tom or leap from high tom to floor tom. No code limits a stroke's force by the time the hand has to travel and lift. planPocket runs only in the jazz-time branch, so a gridded pop or rock fill keeps exact grid times and written velocities.
- What is heard: Fills sound like samples fired in a row. The listener misses the slight broadening and lighter landing as the arms swing to the floor tom, and the firmer repeat once they are there, which is what makes a run round the kit sound like a body moving toward the downbeat.
- Suggested: Give each hand key a place in metres (snare 0,0; rack toms, floor toms, hat, ride and crashes at plausible kit positions). For each stroke in a fill take the distance d from the same hand's last drum and the time T since. Where d/T passes about 2 m/s, land it later by up to 3 ms, the cap research/pop_drums.md M.6 allows, and softer by up to 1.5 dB. Leave the stroke on the next downbeat alone. Apply it to gridded files of any style; a played-in file keeps its own. If a hand plan is built, use its R and L; until then assume alternation.
- Done when: Render the example fill and a control on one tom. In the control, delay and level are unchanged. In the example, the first stroke after each jump is 1 to 3 ms later and 0.5 to 1.5 dB softer than the repeats, and the following downbeat has not moved. At 60 bpm the effect is near zero. A/B the fill at 120 and 160 bpm.

### F. Hand percussion and the world's rhythms

Traditions where the ensemble shares one time-line.

#### T17f1bf44 Samba's sixteenth swing exists only in the singer; shaker, tamborim, surdo, hi-hat, guitar, piano and bass stay on a machine grid

- Where: `src/midifile.cc:6948-6972`; gap, priority 0.30, severity 3.3, confirmed.
- By: Ethnomusicologist of drumming ensembles
- Claim: A Brazilian piece is recognised by name, but the recognition only swaps a triangle for a ganza or caxixi. No percussion, bass, guitar or piano part gets the samba sixteenth feel. The lead singer's samba manner is warped to that feel, and its comment says it matches the shaker, which in fact plays straight.
- What is heard: In a quantised samba at 100 quarters a minute, every shaker, tamborim, hi-hat and cavaquinho sixteenth is exactly 150 ms from the next, so the batucada sounds like a drum machine. With a samba singer the voice moves 15 to 21 ms off a band that does not move with it, so the two flam on the same sixteenths.
- Suggested: Add a planSamba beside planSon, called where `brazil` is true and `northeast` is false, in 2/4 or 4/4, for roles standing on the grid (reuse planSon's 85 % within 9 ms test).
- Use one shared curve by sixteenth, the singer's own: 0, +0.03, -0.025, -0.035 of a beat. Put it in one function that both sing_latam.cc and the plan call.
- Depth 1 for shaker, tamborim, hi-hat and pandeiro (keys 42, 44, 54, 69, 70, 82). About 0.6 for gridded guitar and piano comping and for the bass's sixteenth pickups. 0 for the surdo's main strokes.
- Weights: first and fourth sixteenth full, second and third about 0.75, as EthnicBeats.md section 3 says.
- Halve the depth for bossa. Give it a knob, PJ_SAMBA.
- Done when: Render a quantised 2/4 file named "samba" with shaker sixteenths, surdo, bass and guitar at 100 a minute. The shaker's mean onsets should lie at about 0, +18, -15 and -21 ms from the grid, and the guitar's sixteenths should move the same way. With the samba singer, voice and shaker onsets on the same sixteenth should agree within 8 ms. Then an A/B listen with PJ_SAMBA 0 and 1.

#### Te96d8c74 Balkan and Greek additive metres have no way in: the cycle is read, then thrown away unless the piece is a maqam, and 7/8 is accented in quarters

- Where: `src/director.cc:421-423`; gap, priority 0.30, severity 3.3, confirmed.
- By: Ethnomusicologist of drumming ensembles
- Claim: readIqa recognises 7/8 and 9/8 cycles (3+2+2, 2+2+2+3), but the result reaches the Direction only when the maqam reader calls the piece Eastern. For any other 7/8 or 9/8 piece the metre's weights are counted in quarters from the bar line, so the group heads get off-beat weight and a place inside a group gets beat weight.
- What is heard: In a rachenitsa, a Macedonian 7/8 or a Greek kalamatianos, the pitched parts, bass included, are stressed as a 3/4 bar with an eighth left over. The drums give no weight to the long group, so the limp that makes the dance is flattened and the parts do not agree where the beat is.
- Suggested: Separate the time-line from the tuning.
- Give Direction an additive grouping, found for bars of 5, 7, 9 (not compound), 11, 13 and 15 eighths. Choose among the groupings of 2 and 3 by the low drum's, the bass's and the chord changes' onsets.
- Have both `weight()` and `meterWeightAt()` use its heads: 1.0 the first, about 0.6 the long group's head, 0.4 the other heads, 0.1 the rest.
- Apply the existing PJ_IQA_LEAN shaping (first +3 dB, heads +2, between -3) to kick, tom, snare and tambourine by those heads, without turning on the riqq, the darbuka or the maqam tuning.
- Done when: Render a flat-velocity 7/8 major-key file with moving triads, once in 3+2+2 and once in 2+2+3, with kick, snare, bass and piano. The log should name the right grouping for each. Drum and bass levels at the group heads should be at least 2 dB over the eighths inside groups in both files. Tuning and drum instruments should be unchanged.

#### T3520edc3 A tek typed on key 62 is always a light left-hand ka on the darbuka, even on the cycle's strong tek and at a full accent

- Where: `src/handdrum.cc:1000-1005`; defect, priority 0.25, severity 2.3, confirmed.
- By: Hand percussionist
- Claim: darbukaStroke maps key 62 to kKa before it looks at the iqa' role or the velocity. In a file that writes its high stroke on Mute High Conga, every strong tek of the cycle is played with the ghost's gesture and 0.55 of the tek's speed.
- What is heard: A maqsum typed as 64 for the dum and 62 for the tek, a natural choice since the muted conga is the driest high sound, comes out as strong dums with faint clicks between them. The dum-tek dialogue that names the rhythm is flattened, and an accented 62 cannot stand out.
- Suggested: For key 62, keep the ka where the role is kBetween, or kNone with an ordinary velocity. Where the role is kTek, or the velocity is 12 or more over the side's running mean, play the tek, unless a 60 or 63 also occurs on the part's tek places (then 62 really is the ka). Decide this once per piece in readIqa from the share of tek slots held by 62 against 60/63, and store it as a flag on Iqa.
- Done when: Render maqsum with 64 on the dums and 62 on the teks at equal velocity 95. With PJ_DARB_* unchanged, the teks should be within 2 dB of the same file using 63, where the speed ratio now predicts about 7 dB less. A file with 63 on the teks and 62 between must render as before.

#### T36dac1bd A 12/8 bell time-line is re-accented by the metre: the bembe or Ewe bell's strokes are split into loud open mouth, quieter body and muted crown

- Where: `src/cowbellplan.cc:134-224`; defect, priority 0.24, severity 3.0, confirmed.
- By: Ethnomusicologist of drumming ensembles
- Claim: With flat velocities in 12/8, the cowbell planner ranks the strokes of the standard bell pattern (2-2-1-2-2-2-1) by their distance from the dotted quarters. The bell should be the even reference for the ensemble. Instead it is played as an accompaniment to the bar's four beats, with its off-beat strokes softened, moved to other places on the bell and some of them muted.
- What is heard: In a sequenced bembe, agbadza or other 12/8 piece the time-line everyone should hang on jumps in level by about 2 dB and in colour from stroke to stroke. Its two pickup strokes are choked. The listener hears a bell filling round a 4-beat bar, and the asymmetric cycle is blurred.
- Suggested: Before ranking, test whether the bell keeps a time-line: the same onset set, one or two bars long, in at least 70 % of the bars it plays, asymmetric within the bar (the 12/8 standard pattern and its rotations, son and rumba clave, tresillo and cinquillo). If so:
- Play all strokes open, at one place and within +-0.5 dB of each other, with only the cycle's first on the mouth and about +1 dB.
- Keep the file's velocities where they are not flat.
- Keep the band-following level (PJ_COWBELL_FOLLOW).
- Publish the pattern so that planSon and the hand drums can lean on its strokes.
- Done when: Render key 56 at velocity 90 as 2-2-1-2-2-2-1 in 12/8 for 8 bars with congas (16 strokes or more). The summary should show no closed strokes and one place for strokes 2 to 7, and their levels should agree within 1 dB. Quarter-note or eighth-note bell parts, being symmetric, must render as before.

#### Tf23dbe34 A conga or bongo part written at one velocity never gets its slap or an accent: the hand drums have no pattern planner, though hat, cowbell and tambourine do

- Where: `src/handdrum.cc:718-736`; gap, priority 0.24, severity 3.0, confirmed.
- By: Hand percussionist
- Claim: For a conga or bongo part whose strokes all share one velocity under 105 (common in step-entered files), HandDrumPlayer can only choose the slap and the bass tone from velocity contrast, so the tumbao's slap on 2 never sounds. Outside a piece read as Cuban, no other stage gives the hand drums a metric accent.
- What is heard: In a bossa, pop, funk or disco file with a step-entered conga loop (62 on 1, 2, 3, 63 on 4 and 4-and, all at velocity 90), the listener hears closed taps with no crack on 2. The cycle has no shape, while the hat and cowbell beside it are phrased.
- Suggested: Add a small hand-drum plan beside planCowbell. It runs when the three commonest velocities cover 80 % or more of the part (the test the iqa' pass uses) and the drums are gridded. Find the repeating one- or two-bar figure of keys 60-64, then set velocities by role: the 62 on beat 2 +12 (a slap by the existing rule), other 62s -10, the 63/64 pair on 4 and 4-and +4 and +6, the bongo's 1 and 3 +6 and its 61 on 4 +4. Scale the slap's lift down in a ballad. Where the file's own velocities vary, apply at most 40 %, as the iqa' pass does.
- Done when: Render 16 bars of the flat tumbao above at 110 bpm, all velocities 90, with PJ_HD_LOG=1. The 62 on beat 2 should log a slap (r >= 0.93, K 14) in most bars, where today it never does. A file with varied velocities should change by no more than 40 % of the plan.

#### Tcfdd1d3f The riqq's woven kas and shakes are the same row in every cycle: no variation, only a finger roll every other phrase

- Where: `src/tambplan.cc:568-588`; improvement, priority 0.24, severity 3.0, confirmed.
- By: Specialist of variation
- Claim: In an Arabic piece with a recognised iqa', the riqq player's added strokes are read from the fixed row `iq.row` for every cycle, at fixed ratios of the strong velocity. The planner has no random or phrase-dependent choice of stroke, so with a steady band all cycles of a phrase but the last are identical in the strokes planned, their places and their levels.
- What is heard: In a four-minute maqsum or baladi, a listener hears the same ghost pattern about a hundred times with an identical accent shape. A riqq player keeps the dums and teks and constantly changes the filling, so the part sounds like a loop beneath a living melody.
- Suggested: Leave the dums, teks and file notes alone and vary only the added strokes. Per phrase, choose one of three densities of the row (bare: only the kas leading into a tek or dum; the row; the row with a split ka), following the band's level through a leaky integrator of about two phrases. In the phrase's third cycle leave out or exchange one ka or shake, and in the last cycle thicken into the downbeat when no roll is played. Let the ghost level (0.42 and 0.45) drift by about 1.5 dB with a 1/f walk. Seed by the phrase so a render repeats.
- Done when: Print the added strokes by cycle for a steady maqsum file with a flat key 54 part. Today consecutive cycles inside a phrase are identical in place and velocity. Afterwards at least one stroke should differ in the third and fourth cycle of most phrases, neighbouring phrases should differ in density, and all dums and teks should be unchanged. A/B 16 cycles with PJ_RIQQ_FILL=1 old against new.

#### Te85981a1 Noisy hand-drum calibration rows flatten loud conga and bongo strokes: a written 96-to-127 accent gets about 1.5-2.5 dB instead of 4.3

- Where: `src/drumkit.cc:658-797`; defect, priority 0.24, severity 3.0, confirmed.
- By: Specialist of dynamics and accents
- Claim: drumVelocity inverts each drum's measured 'own' row, and the rows for the open conga and bongo keys (60, 61, 63, 64) are not smooth: they jump far more than the model's velocity law between two grid points and then fall. Inverting the running maximum squeezes the file's loud half into a few stroke velocities, so the played accent is a fraction of the target.
- What is heard: In a tumbao or martillo the written accents barely stand out of the pattern, and a crescendo from mf to ff on open tones almost stops growing above about velocity 90. The hardest open high conga is struck at 92 of 127, so the forte colour of the model is never heard from a file.
- Suggested: Re-measure keys 60-64 (and 65, 66) as was done for the guiro: at least 16-80 strokes a grid point, averaged in power, with today's model. Until then, replace each of these rows by a fit of the model's law, own(v) = own(96) + 33.3*log10(v/96), with own(96) from the averaged level. As a guard for all keys, reject or smooth a row whose step between neighbouring grid points differs from its own fitted slope by more than 2 dB.
- Done when: With PJ_DRUMCALDBG=1, the printed strokes for keys 60, 61, 63 and 64 at file 64, 96, 112, 127 rise without plateaus. Render 40 strokes each at file velocity 96 and 127 on keys 60, 61, 63, 64: the mean K-weighted level step is 4.3 +-1 dB. A/B a tumbao with taps at 96 and accents at 120.

#### Tc585d7dd With congas and bongos in an Arabic piece, the low bongo is read as a high voice but played as a dum, and that deeper stroke is not levelled: about 6 to 9 dB too loud

- Where: `src/handdrum.cc:750-755`; defect, priority 0.18, severity 2.0, confirmed.
- By: Hand percussionist
- Claim: The iqa' reader counts key 61 as a high (tek) voice when congas are present, and that is the only case in which the bongo model still plays in such a piece. The bongo player nevertheless makes every 61 a dum except on a tek slot or between slots. It moves the hand 0.22-0.30 of the radius inward after the level compensation was computed, so the stroke jumps in level.
- What is heard: Where a darbuka and bongos play together, a 61 on the cycle's dum slot (and every 61 when no known cycle is recognised) lands as a second, louder dum on top of the darbuka's. It covers the leading drum's low stroke instead of answering it from above.
- Suggested: In the iqa' branch, treat the bongo's drum 1 as a high voice when iq.congas is set: a tek on tek slots, otherwise a light open tone at the drum's normal place. Where the bongo's dum does remain (PJ_DARBUKA=0 without congas), set `aimDr = r - rHand` after the move, with aimW 0.5 to 1 as the rebound stroke does.
- Done when: A maqsum with 64/63 on the darbuka and 61 doubling the dum slots at velocity 90, bongo soloed: with PJ_HD_LOG=1 the 61s should log r near 0.85, not 0.55-0.63. Their mean level should be within 2 dB of the same 61s rendered with PJ_DIRECTOR_IQA=0.

#### Tc85d9d9e The Cuban lanes never learn which bar is the clave's three-side, and the piano's montuno is left out of them

- Where: `src/sonplan.cc:87-181`; gap, priority 0.15, severity 2.3, confirmed.
- By: Ethnomusicologist of drumming ensembles
- Claim: The son plan places and weighs every stroke by its eighth within one bar. The clave is a two-bar cycle, so its 3-side and 2-side are treated identically, whatever the claves in the file play. The piano is only listened to and never moved, so a gridded montuno does not join the bass and hands.
- What is heard: In a quantised salsa the listener hears no difference between the tense 3-side and the resolving 2-side: conga, bell, bass and piano shape both bars alike. On the and of 2 and on 4 the bass moves 6 ms early (more at slower tempi) and the maracas about 8 to 14 ms late, while the piano montuno that should lock with the bass's anticipation stays on the grid.
- Suggested: Before the lanes, find the clave's direction and phase.
- Correlate the claves (75), side-stick, cowbell and piano onsets with the four two-bar templates (son and rumba, 3-2 and 2-3), per 8 bars. Demand a clear margin, else keep today's one-bar lanes.
- Let the side modulate the weights by about 1 dB: the bombo (and of 2) and the ponche (4) leaned on in the 3-side, beats 2 and 3 in the 2-side, applied to conga, bell, bass and piano accents.
- Add a piano role for gridded parts (programs 0 to 7): the bass's lane at half depth on the anticipations, 0 to +3 ms elsewhere.
- Print the side found.
- Done when: Take a quantised 4/4 salsa file with key 75 in 2-3 and the same file with the clave shifted by one bar. The log should report opposite sides, and the bass, conga and piano accents should swap bars with it. The gridded piano's mean offset on 4 and the and of 2 should lie within 4 ms of the bass's lane there. A played-in piano must be unchanged.

#### Tffe1e5da The darbuka plays only the written dums and teks: the iqa' row's ka ghosts are added for the riqq but never for the hand drum

- Where: `src/tambplan.cc:566-588`; gap, priority 0.05, severity 2.3, uncertain.
- By: Hand percussionist
- Claim: The iqa' table holds the light strokes between dum and tek for each cycle, and they are generated only as key 54 strokes where a tambourine already plays. A darbuka part written as a bare maqsum stays a skeleton for the whole piece.
- What is heard: In a Middle Eastern file with darbuka and no tambourine, the cycle comes round as five identical bare strokes a bar. The ka chatter between the strokes, which carries the flow of a maqsum or baladi, is missing, and phrase ends have nothing leading into the next dum.
- Suggested: When iqa.n > 0 and darbukaPlays(), add key 62 strokes at the row's 'k', 's' and 't' places where nothing is written within 75 ms. Use 30-45 % of the local dum velocity and the existing Iqa::lean timing. Reuse the riqq's restraint: none where the tune has 4 or more onsets around the place or the hats fill the sixteenths, and leave the 's' places to the riqq when one plays. Thin them in the first cycle of a phrase, fill them in the last, and add nothing when the file already writes strokes between the cycle's. Put it behind a knob such as PJ_DARB_FILL.
- Done when: A 16-bar bare maqsum (64 and 63 only, no key 54) at 100 bpm: count darbuka onsets a bar, 5 today, 7 to 9 after, with the added ones 10 dB or more under the tek. A file whose darbuka already plays sixteenths gains none. Then an A/B listening with the owner.

### G. The kit, bass and piano in one room

Three players of one trio should stand together.

#### T608bfafa The upright bass of a jazz trio is seated like an orchestra's bass section, 2.5 m to the right of a kit and piano that stand at the centre

- Where: `src/midifile.cc:9548-9573`; defect, priority 0.41, severity 3.0, confirmed. Checked again **by reading**.
- By: Recording and concert sound engineer
- Claim: With two or more melodic parts, the stage seating uses the orchestral string table for every kind of piece. `double-bass`, the plucked jazz upright, gets x = 0.95 * 2.6 = +2.47 m, while the piano has no entry and channel 9 is excluded, so both stay at x = 0. There is no test for a jazz band or trio.
- What is heard: In a trio the bass's pluck, finger noise and overtones come almost from the right loudspeaker alone, while its fundamental and the kick are in the middle. Bass and kick do not fuse into one rhythm section, the image is lopsided with nothing on the left, and on headphones the bass line pulls to one ear.
- Suggested: When jazzPiece(), jazzBand or a drum kit with a groove is present and the piece is not an orchestra, use a combo layout: bass about 0.4 to 0.6 m to one side beside the kick, piano about 0.8 m to the other side, kit centre or slightly behind. Keep the orchestral table for gOrchestraFile.
- Done when: Render the bass stem of a piano, bass and drums file and measure the left-right level difference of the first 5 ms after plucks in 300 to 3000 Hz. It is about 11 dB now and should be 3 dB or less, with an orchestral file's contrabasses unchanged. A/B listen on headphones.

#### Tb1da337a In a jazz ballad the upright bass plays in a 0.5 s studio while the kick and the piano ring in the 1.8 s hall

- Where: `src/ensemble.cc:328-332`; defect, priority 0.41, severity 3.0, confirmed. Checked again **by reading**.
- By: Recording and concert sound engineer
- Claim: Every instrument of family "bass" goes to reverb channel 0, the small room, which is the studio (150 m3, 0.5 s) whenever the main room is 600 m3 or more. The plucked acoustic double bass is in that family. The kit and the grand use the main room, so the three members of one acoustic trio are heard in two different rooms.
- What is heard: At slow tempo, where the space is most exposed, the bass notes stop in a small dry room while the brushes, kick and piano bloom for almost two seconds behind them. The bass sounds overdubbed, and the kick and bass, which should make one low end, have different tails and distances.
- Suggested: For an acoustic double bass in a jazz, folk or orchestral piece use the main room's volume and decay, with a lower late send in the bass to keep it clear: for example 4 dB less late field than the kit and a high-pass near 100 Hz on what feeds the reverberation. Keep the small room for synth and electric basses. Knob-gate it so the present sound can be compared.
- Done when: In a jazz ballad file read the ensemble's printed room for the double bass (today `small room: studio (150 m3, RT60 0.5 s)`) against the kit's hall. After the change, the decay time of the bass stem at 250 to 1000 Hz after a stopped note should be within 20 % of the kick's and piano's, and the bass line's note-to-note clarity should be judged by A/B listening.

#### Ta5d2f174 One kit stands at many distances: each drum's level trim goes on its direct sound only, so crash and hi-hat are bone dry while the kick is far back in the hall

- Where: `src/ensemble.cc:1452-1465`; defect, priority 0.30, severity 3.3, confirmed.
- By: Recording and concert sound engineer
- Claim: The room receives each drum's sound with its level trim divided out, and the trim is put back only on the direct sound and early reflections. A drum's direct-to-reverberant ratio therefore shifts dB for dB with its loudness trim, a calibration number unrelated to distance. Across the kit the trims run from -4.3 dB (jazz kick) to +27.3 dB (crash), so the pieces of one kit differ by up to about 31 dB in dryness.
- What is heard: In a jazz trio in the hall the kick sounds several metres back while the hi-hat and crash seem to be at the listener's ear with no tail in the room. The 1.5 m set-back made so the kit would match the distanced piano reaches the kick and hardly the cymbals. The dry, close highs also sit in front of the soloist in the 2 to 5 kHz range.
- Suggested: Give the acoustic kit (channel 9 instruments of family drum, tom and cymbal that are not circuits) one common wet reference. Compute the send so the direct-to-late ratio is that of trim 0 dB for every drum, with a small intended spread (kick 3 dB drier, crash 3 dB wetter), using the existing `send` factor and holding total loudness with `make`. As a first step, listen to PJ_CYM_REVERB at 0.5 and 1. Keep the level that reaches neighbouring players limited, which was the original reason for removing the trim.
- Done when: Render one stroke each of kick, snare, hi-hat, ride and crash in the hall, once with the late field only and once with the early sound only (PJ_ROOM_OUT separates them). Tabulate early-over-late energy per drum. Today the spread should follow the trims, about 20 to 30 dB. After the change it should be within about 6 dB, with each drum's loudness within 0.5 dB of before.

## The 20 experts

1. Jazz drummer of the big band and the trio: setting up, supporting, leaving room
2. Session drummer of pop, rock and soul: the pocket
3. Principal orchestral percussionist
4. Timpanist: harmony, weight and the conductor's right hand
5. Biomechanist of the drummer's body: hands, feet, sticks, rebound
6. Physicist of membranes, plates and shells
7. Cymbalist: ride, crash, hi-hat as one breathing metal section
8. Microtiming and groove scientist
9. Bassist: the marriage with the drummer
10. Pianist of the rhythm section
11. Psychologist of emotion in groups
12. Conductor: what the director tells the percussion, and hears from it
13. Composer and arranger: the drums as form
14. Hand percussionist: conga, bongo, darbuka, cajon, frame drum, tabla
15. Ethnomusicologist of drumming ensembles
16. Chamber musician: listening and shared responsibility
17. Specialist of dynamics and accents
18. Recording and concert sound engineer: the kit in the room
19. Specialist of variation: repetition that lives
20. Listening-test designer: is the collaboration measured?
