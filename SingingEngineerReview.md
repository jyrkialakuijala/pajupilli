# The singer: a sound engineer's review (2026-12-06)

Two reviews by a sound engineer (pitch correction, compression, microphones, EQ), asked by the owner: the chains across all styles; the voice at the microphone and pitch correction. Working ranges from studio practice; doubts marked "(to check)". Their candidates are gathered in SingerRequirements.md 2.17, the corrections applied there (S1, Y15). Each review keeps its own numbering (EN, M).

## A sound engineer's review: requirements and the engineering view across all styles

Reviewer's chair: recording, editing and mixing vocals (pitch correction, compression, microphones, EQ, reverb, delay,
doubling, saturation) across classical, jazz, pop, rock, hip hop, electronic and traditional recordings.

Read: SingerRequirements.md in full; SingingVoiceProfiles.md aspects 21-23 for all 267 styles and aspect 14 for the
styles where dynamics and the microphone meet (Lied, Verdi, gospel, crooning, jazz ballad, cool jazz, R&B, arena rock,
death metal, grunge, contemporary pop, bedroom pop, EDM, rap, melodic rap, spoken word, musical-theater belt, country,
fado, tarab, khayal); the engineering sentences in SingingBreathing.md, SingingTechniques.md, SingingVibrato.md and
PracticingSinging.md 6 (which asks: "Is the singer's chain in the pop room (band-room) one?"). Not read in full:
SingingStyles.md, SingingOrnaments.md, SingerLanguages.md (only grepped for engineering terms).

Numbers below are working ranges from studio practice, not citations. Where I am not sure, it says "(to check)".

---

### Observations

#### What the documents get right

1. **The venue and the era are described for every style, and mostly correctly.** Aspects 21-23 give the room (often
   with an RT60), the microphone practice of the period and today, and what the listener expects. For an engineer
   this is the right frame: the genre's "sound" is the room plus the capture plus the processing, and the documents
   name all three per style.
2. **"No pitch correction" is attached exactly where correction would destroy the music**: non-tempered and just
   tunings (Georgian polyphony #42 and #169, Turkish makam's koma #199, Naturjodel's alphorn fa #156, barbershop ring
   #142, Baltic sutartinės' beating seconds #161, khayal's shruti #211, Carnatic gamaka #216, contemporary chamber
   choir #37). That is correct and important: a chromatic corrector would pull these intervals to 12-TET.
3. **The processing-as-the-sound styles are recognized**: hard Auto-Tune as timbre (EDM topline #112, hyperpop #113,
   melodic rap #119, trap #120, reggaeton #190, mahraganat #197, Afrobeats #245, modern raï #198, dangdut koplo #239),
   slapback (rock and roll #85, rockabilly #86, honky-tonk #152), ADT and Leslie (#87, #89), gated and digital reverb
   (#101, #107), the "enka echo" (#228), the long wet reverb of arabesk (#201), cải lương (#236), luk thung (#237),
   Ethiopian pop (#254), distorted PA horns (qawwali shrines #215, Greek panigyri #167, mor lam #238, Ethiopian church
   PA #43). The documents are right that in these styles the effect is not a decoration but the identity.
4. **Working the microphone is named as a singer's technique**: the crooner (#65), the jazz ballad singer (#66),
   gospel (#53), spoken word (#122), mawwal (#193), Umm Kulthum at 1-2 m (#192), enka (#228), trot (#233), long song
   (#208), legit vs pop body-mic practice (#136-#138). This is the single most important link between the singer and
   the engineer, and the documents have it.
5. **SingingBreathing.md sees the compressor's effect on breaths**: compression lifts intakes; engineers keep, lower,
   move or cut them; hard Auto-Tune passes unvoiced breaths untuned (the contrast "raw breath between robotic notes",
   correct and a real hallmark of the trap/melodic-rap sound); a clean onset is needed so correction tracks.
6. **Aspect 14 states the key fact for pop** (#110, #137): "heavy compression keeps the lead level almost constant, so
   loudness contrast is made by timbre (air vs belt) and arrangement." That sentence should be promoted into the
   requirements (see "Missing or wrong", item 2).
7. **Y15 (the pop compressor chain) has the right shape**: serial compression, a fast peak stage then a slower
   leveling stage, release by tempo and genre, a de-esser, breaths managed. H22 names the right hazard (a pop voice
   uncompressed in a dense mix, a classical voice compressed).

#### What is right but too vague to build from

8. **Aspect 23 is outcome language, not settings.** "Voice on top", "moderate reverb", "light compression",
   "polished" appear in nearly every style. Almost no style gives: microphone distance (given for about 15 styles),
   high-pass frequency (never), gain reduction in dB (never), reverb pre-delay (never), delay times (only Sun's
   slapback), vocal-to-band balance (never). An implementer cannot tell "moderate" (1.2 s plate, 40 ms pre-delay,
   return 14 dB under the dry voice) from "generous" (2.5 s hall, return 6 dB under). The chains section below gives
   ranges per family to fill this gap.
9. **"Natural reverb, no processing" for classical styles is an idealization.** Classical recordings are (a) spot
   mics blended under a main pair, usually with the spots delayed to align with the main pair, (b) gain-ridden by hand
   on the faders over the work (a few dB, slowly), (c) often lightly limited or compressed at mastering or broadcast,
   (d) edited from many takes. The listener's reference for "unprocessed" is therefore an edited, ridden, spot-assisted
   balance. This matters for S1 (see item 2 of "Missing or wrong").
10. **Many styles list two opposite eras in one line** (e.g. #150 country: 1960s echo chamber, modern Auto-Tune; #165
    sevdah vs turbo-folk; #186 MPB vs sertanejo universitário). The renderer needs the era as an explicit choice, not
    an average (see requirement EN17).

#### Factual points to check in aspects 21-23

- **#65 crooning, "a few centimeters from a ribbon (RCA 44)"**: a ribbon at a few centimeters gives an enormous
  proximity boost (see EN3's numbers); Sinatra's Capitol sessions are usually described with a U47 at a short but
  normal working distance (perhaps 15-30 cm) (to check). "A few centimeters" overstates it for the classic crooners;
  it fits Astrud Gilberto, João Gilberto (#72, #185) and modern whisper pop better.
- **#61 Chess's echo** is already marked (to check); keep it marked.
- **#33, #34, #135 and others** are fine. **#110**'s "10-20 cm" for close condensers is right; many pop sessions are
  10-15 cm with a pop filter.
- **#137 "110 dB SPL at the mic"** for belts at a hairline mic is plausible (to check); the point stands either way:
  the board compresses the top.
- **#157 kulning "over 110 dB at 1 m"** is already marked (to check).

#### SingerRequirements.md from the engineer's chair

- **Y15 is placed as a requirement of the singer, but it is a requirement of the channel after the singer.** A
  compressor belongs to the vocal channel (after the microphone, before the reverb send), not to the voice. If it is
  built into the singer, it will also be applied where it must not be (classical, chant, field styles), and it cannot
  act on the right signal (see the next point).
- **The order of the chain is not stated, and it matters more than any setting.** On a real record the lead vocal is
  a close, nearly dry signal that goes through HPF, EQ, compression and de-essing, and only then into a reverb and
  delay send. If pajupilli renders the singer into its floating room (Y3) and then compresses the room output, the
  compressor will pump the reverb tail and lift the room on every soft note: an unmistakable "wrong" sound. PracticingSinging.md's
  open question ("Is the singer's chain in the pop room one?") has a definite answer: the chain sits on the dry close
  signal, and the room is fed from after the chain.
- **Y15's numbers have one error**: a FET "peak catcher" with a 15-40 ms attack is not a peak catcher. In practice the
  fast stage has an attack of roughly 0.1-3 ms (the 1176-style range is sub-millisecond) with a ratio of 4:1-12:1 and
  2-5 dB of reduction on peaks; the 15-40 ms attack that lets consonants through belongs to the leveling stage (VCA or
  a slower FET setting), and an opto stage has a program-dependent attack around 10 ms and a two-stage release (fast
  part tens of ms, slow part 0.5-5 s). Two common chains: (a) FET fast then opto slow, (b) opto first (gentle leveling)
  then FET for peaks. Both exist; neither has 15-40 ms on the peak stage.
- **Y15's "30-40 dB range evened for the mix"** is the right idea but misses the first step of every modern vocal
  chain: clip-gain or level automation before compression (phrases and words leveled by hand, 3-10 dB moves), so the
  compressor works within a 10-15 dB window instead of 30-40 dB. Without it, settings that sound right on the chorus
  crush the verse or ignore it.
- **S1 (37 dB from ppp to fff) is a source requirement and is right as such.** It is the voice-range-profile number at
  a fixed distance. What reaches the listener differs by family (see "Chains by style family", the dynamics table):
  most of it survives in Lied and opera, less in a ridden classical recording, and only 6-12 dB of it survives as
  level in a pop mix. In pop the rest must be carried by timbre (S2), breathiness and the microphone. S1 should keep
  its 37 dB at the source, and gain a sibling: the dynamic must be recognizable after loudness normalization (EN1).
- **Y4 (balance) has no number and no method.** It is measurable; see EN11.
- **Goal 3 "from physics" covers the voice; the microphone is also physics.** Proximity, off-axis loss, the breath's
  air jet on a capsule, the near-field level change with distance: all are physical and all are part of the styles'
  sound (EN2-EN6).
- **The hazard table has no hazards for the capture and the processing.** Candidates: the compressor on the room
  (pumping reverb), a dead-quiet voice with no breath or mouth noise in an intimate close-mic style, sibilance too
  strong after compression, a corrector applied to a microtonal style, the classical voice ridden flat, the pop voice
  covered in the 1-4 kHz band. See "Missing or wrong" item 11.

---

### Missing or wrong

1. **The chain is missing as a component.** There is the voice, and there are rooms with microphones. Between them a
   real vocal passes through: microphone (type, pattern, distance, angle), preamp (sometimes saturation), HPF, corrective
   EQ, compression (one to three stages), de-essing, tonal EQ, pitch correction (where the style uses it), saturation,
   then sends to reverb and delay, plus doubles and harmonies on their own channels. The requirements should name this
   chain, its order, and who chooses its settings (the director, by style and era).
2. **Perceived dynamics are not the same as level.** After a pop chain, a pp verse and an ff chorus may differ by only
   3-8 dB in short-term loudness, and the listener still hears pp and ff, because the spectrum, breathiness, register
   and consonant force changed. In classical recordings the singer's 37 dB is partly kept (the engineer rides a few dB
   at most, and the room is part of the dynamic: at pp the reverb share rises). A requirement is missing that the
   dynamic marks are recognizable from the timbre alone, at equal loudness (EN1). That is S2 made testable, and it is
   the one dynamics test that holds in every family.
3. **The microphone's near field is missing.** Proximity effect (bass boost with closeness for directional mics),
   inverse-square level change at short distance, plosive wind, the voice's own directivity as the singer turns, and
   off-axis coloration of the microphone. Without them "playing the microphone" (Y9, Y13, Y16) cannot happen.
4. **Plosives, sibilance, mouth noise and breaths as signal components are missing.** For an engineer these are four
   separate problems with four separate tools (pop filter or angle; de-esser; de-click or edit; clip gain on breaths).
   A synthesized voice must produce them at realistic levels and spectra so the tools behave as on a real voice, and so
   intimate styles do not sound sterile. Today W3 covers only the consonants' musical balance.
5. **A dry, mono, 48 kHz close-microphone stem is not required.** Every real-world chain (and any later Melodyne or
   Auto-Tune pass the owner may want to try) needs the vocal alone, dry, with the room as a separate stem. It is also
   the best debugging aid for every other singer requirement.
6. **Pitch correction is mentioned per style but not specified.** The documents say "light", "transparent",
   "audible", "hard". The behavior that defines each (retune time, humanize, flex, scale, what happens to vibrato,
   scoops, falls, breaks and noise) is not stated. See "Pitch correction" in the chains section and EN12-EN15.
7. **Doubles and stacked harmonies are treated as one voice repeated.** A real double is a second performance: timing
   differs by roughly 5-30 ms per syllable, pitch by a few cents, vibrato phase is independent, and engineers lower or
   remove the sibilants and hard consonants on the doubles so only the lead's land. ADT, chorus and a pitch-shifted
   copy are different, cheaper sounds (EN16).
8. **The Lombard effect is missing.** Singers in a loud band sing louder, brighter and with more twang without
   deciding to; with in-ear monitors less so. The singer's effort and spectrum should respond to the accompaniment's
   level in the bands where it masks the voice (EN10).
9. **The medium of an era is missing**: the acoustic horn (before 1925: narrow band, singers stepping back on loud
   notes), the ribbon era, tape saturation, the telephone or radio EQ, vinyl and cassette artifacts in lo-fi and
   trip-hop. These are style markers in aspect 22-23 (#21, #45, #60, #63, #77, #114, #213), and the requirements could
   choose to support some of them or to state they are out of scope (EN17).
10. **Monitoring and the singer's hearing**: in pop and musical theater the singer hears through in-ears or wedges;
    in classical through the room. This affects intonation and level (P1, P8 tune by what is heard). Not a priority,
    but the "what the singer hears" signal should be named for the tuning by ear.
11. **Hazards to add** (scored as section 4 does; my estimates, for round 2 to re-score):

    | # | hazard | effect | S | O | D | note |
    |---|---|---|---|---|---|---|
    | H24 | compression applied after the room (reverb pumping, room lifted on soft notes) | an amateur, swimming vocal | 4 | 3 (unknown: the chain is not specified) | 2 | EN8 |
    | H25 | intimate styles with no breath, mouth or air detail | a sterile, "machine" closeness | 3 | 4 | 4 | EN5, EN6 |
    | H26 | sibilance or plosives out of proportion once compressed | spitting, popping | 3 | 3 | 2 | EN4, EN5 |
    | H27 | chromatic correction on a microtonal or just-tuned style | the tradition's intervals flattened | 5 | 2 | 2 | EN15 |
    | H28 | the dynamic marks unrecognizable after compression (only level changed, not timbre) | "pp and ff alike" in every pop song | 4 | 4 | 3 | EN1 |
    | H29 | the voice masked in 1-4 kHz by the band, or sticking out by 6 dB or more | lost words or a karaoke balance | 4 | 3 | 2 | EN11 |
    | H30 | a "double" that is a copy (phasing, chorus) where the style needs two performances | a cheap, flanged chorus | 3 | 3 | 3 | EN16 |

---

### Chains by style family

Ranges, not recipes. "GR" is gain reduction. "Return" is the reverb's level relative to the dry vocal in the mix at
the same moment (a rough way to express wetness). Male/female HPF corners differ by about half an octave. Every
number is a working range from practice; doubtful ones say so.

#### A. The near field: what the microphone does to a voice

Before the per-family chains, the physical effects a synthesized voice must pass through to be "engineerable":

- **Inverse square at short distance:** 5 cm to 10 cm is -6 dB, 5 cm to 20 cm -12 dB, 5 cm to 40 cm -18 dB. This is
  why a singer pulling back 15 cm on a belt is a 10-12 dB "compressor" (#53, #66, #192, #228, #233). The mouth is not a
  point source at 2-5 cm, so the law flattens very close (to check: below about 3-5 cm).
- **Proximity effect (directional mics):** for a point source and an ideal cardioid, my estimate of the bass boost at
  100 Hz is about +15 dB at 5 cm, +9 dB at 10 cm, +4 dB at 30 cm, negligible beyond 1 m; a figure-8 ribbon more (about
  +20 dB at 5 cm) (computed from the spherical-wave gradient response; to check against a measured mic). An omni (body
  mics, measurement mics, classical pairs) has none.
- **Plosive wind:** the air jet of /p b t/ (and of breath releases) reaches a capsule on axis within about 20-40 cm and
  gives a low-frequency thump below about 150 Hz, far louder than its acoustic sound. Engineers avoid it by a pop
  filter, by angling the mic 10-30 degrees off the mouth axis, or by placing it at nose or chin height. It is a
  capsule-and-airflow effect, not an acoustic one, so a model of the voice's sound alone will never produce it.
- **Voice directivity:** low frequencies are near omnidirectional; the singer's formant region and sibilance (about
  2-10 kHz) are beamed forward. At 90 degrees the 2-8 kHz band drops by roughly 5-10 dB and behind the head by 15-20 dB
  (to check: Monson et al., JASA 2012, "Horizontal directivity of low- and high-frequency energy in speech and
  singing"). A singer turning away from a close mic therefore gets darker and quieter at once; a singer turning in a
  hall changes the direct-to-reverberant ratio by frequency.
- **Mic off-axis coloration:** most cardioids lose top above about 5 kHz off axis; ribbons roll off top on and off
  axis; the hairline omni of musical theater sits above the mouth and needs about +3-6 dB in the 2-6 kHz region to
  recover presence (to check).
- **Breath, mouth and lip noise:** at 5-15 cm they are part of the sound; at 1 m they vanish. They should scale with
  distance like the voice but with their own spectra and directivity (mouth clicks are high-frequency and forward).

#### B. Per family

##### B1. Classical solo with piano or orchestra (Lied, mélodie, opera, oratorio, art song; styles 7-35)
- **Microphone:** main pair (omnis spaced or a near-coincident pair) 2-5 m from the ensemble; soloist spot
  (small- or large-diaphragm condenser, cardioid or omni) 1-2 m, at or a little above mouth height, aimed slightly off
  axis. Lied: singer in the piano's curve, spot 1-1.5 m. The spot is time-aligned to the main pair (delayed by its
  distance difference, a few ms) and mixed under it, enough to add words and presence (my habit: 6-12 dB under the
  main pair's level for the voice; to check as a general figure).
- **EQ:** HPF 30-60 Hz gentle or none; broad moves only (±1-3 dB); sometimes a small dip at 2.5-4 kHz on a piercing
  spot, never a pop "air" lift.
- **Compression:** none on the voice. Manual gain riding over the work (slow fader moves of 2-6 dB, prepared from the
  score) in broadcast and some releases; a transparent limiter at mastering only for peaks. Opera broadcasts compress
  a little more.
- **Pitch correction:** none as a rule. Occasional surgical fixes on single notes exist in some modern classical and
  crossover releases (to check, it is not openly documented); never as an audible effect.
- **Effects:** the hall itself, RT60 1.2-2.5 s (concert hall), 3-7 s (cathedral). An artificial reverb may be added to
  a dry spot, matched to the hall, with pre-delay 20-40 ms. No delays, no doubling.
- **Perceived dynamics:** the 30-40 dB source range survives as perhaps 20-30 dB in the recording (to check); the room
  makes pp audible by raising its reverberant share. S1's full range is needed here.

##### B2. Choral, chant and early music (styles 1-6, 36-52, 58, 142, 146, 161, 169-170, 263-264)
- **Microphone:** a pair (often spaced omnis) 3-6 m from the group, higher than the singers; outriggers; section spots
  only for balance. Field and folk groups: one pair or one mic inside the circle (#56, #170).
- **EQ, compression:** almost none. Russian basses (#41): no HPF; low end kept full.
- **Pitch correction:** none. Just tuning, beating seconds and drones are the point.
- **Effects:** the building (2-8 s). Pre-delay naturally given by the distance to the walls.
- **For pajupilli:** this is already the choir's world; the requirement is that nothing of the pop chain leaks into it.

##### B3. Close-microphone jazz and crooning (styles 64-75, 73, 180, 185, 72)
- **Microphone:** ribbon (figure-8) or large-diaphragm condenser at about 10-30 cm for crooners; 3-10 cm for whisper
  styles (bossa, cool jazz). Proximity warmth is wanted; a soft pop filter or a slight angle.
- **EQ:** HPF 50-80 Hz (keep the proximity warmth); a dip at 200-400 Hz if boomy (-2 to -4 dB); little presence boost
  on ribbons, sometimes +2 dB at 3-5 kHz on condensers. No bright air shelf on vintage sounds.
- **Compression:** opto or tube variable-mu, 2:1-4:1, 2-6 dB GR, attack medium (10-30 ms), release slow (0.3-1 s or
  program-dependent). The singer's own mic technique does most of the work.
- **Pitch correction:** none in the classic recordings; modern jazz releases sometimes use Melodyne on single notes
  (to check). Never audible.
- **Effects:** echo chamber or plate, 1.5-2.5 s, pre-delay 30-80 ms, return about 10-16 dB under the voice; bossa
  drier (short plate or room, 0.5-1 s).
- **Perceived dynamics:** narrow in level (pp-mp), wide in color: breath, closeness, the vibrato's tail.

##### B4. Vintage pop, early R&B, soul, rock and roll, doo-wop, honky-tonk (styles 77-87, 152, 151)
- **Microphone:** ribbons and dynamics (RCA 44/77, Shure 55, later U47) at 10-30 cm; groups on one mic balancing by
  distance.
- **EQ:** console EQ, broad; HPF often fixed around 50-100 Hz.
- **Compression:** tube limiters (Fairchild, Teletronix) 3-6 dB; tape compression on top.
- **Pitch correction:** none.
- **Effects:** slapback tape echo about 80-150 ms (Sun: around 100-130 ms, to check), one repeat, 6-12 dB under the
  voice; echo chambers 1.5-3 s on Motown and doo-wop; double tracking from 1960s; ADT from 1966.
- **Medium:** tape saturation, limited top end (rolled above about 10-12 kHz on many records, to check).

##### B5. Rock and metal (styles 88-106, 91, 153)
- **Microphone:** dynamic (SM57/58, SM7-type) at 2-10 cm on stage and often in the studio for screams; a large-diaphragm
  condenser at 10-20 cm for clean parts. Cupping the grille (#97) raises low mids and narrows the pattern.
- **EQ:** HPF 80-150 Hz; cut boxiness at 250-500 Hz (-2 to -5 dB); presence +2-6 dB at 2-5 kHz to cut the guitars;
  notch harsh resonances 2-4 kHz on screams; air shelf moderate.
- **Compression:** fast FET, 4:1-20:1 (the "all buttons" setting for aggression), 5-12 dB GR, attack 0.1-3 ms,
  release 50-150 ms; then opto 2-4 dB; parallel compression (a heavily crushed copy blended 20-40 % under) common.
- **Saturation:** tape, tube or amp simulation; distortion on the vocal is a style marker (#100 punk, #103 lo-fi indie,
  #98 black metal).
- **Pitch correction:** none in vintage; modern rock and metal: transparent Melodyne (pitch center 50-100 %, vibrato
  kept); clean metalcore choruses tuned tightly (#99).
- **Effects:** plate 1-2 s, pre-delay 40-100 ms; delay throws (1/8, 1/4 or dotted 1/8) on line ends; screams with
  repeating delay tails (#94); grunge verses dry, choruses doubled (#102); death metal dry and layered (#97).
- **Perceived dynamics:** level range after the chain 4-8 dB; the quiet-loud contrast (#102) lives in register, grit
  and doubling.

##### B6. Contemporary pop, R&B, CCM, K-pop, J-pop, Latin pop, adult contemporary, modern country (styles 57, 81-82, 108-111, 123-126, 130-134, 150)
- **Microphone:** large-diaphragm condenser, cardioid, 10-20 cm, pop filter, slightly off axis or at nose height;
  whisper parts closer (5-10 cm). Home studios: the same at worse rooms (#111).
- **Clip gain / rides first:** phrases and words leveled by hand, 3-10 dB moves; breaths lowered 3-10 dB, not
  removed (removed breaths sound edited).
- **EQ (corrective, before compression):** HPF 70-100 Hz (male), 90-150 Hz (female); dips at 200-500 Hz (-2 to -4 dB);
  narrow notches on room or nasal resonances (often 1-3 kHz, -2 to -6 dB, dynamic EQ preferred).
- **Compression:** serial, total 8-15 dB GR on loud parts. Typical: fast stage (FET or VCA) 4:1-8:1, attack 0.5-5 ms,
  release 50-120 ms, 3-6 dB; leveling stage (opto) 3:1-4:1 effective, 3-6 dB; sometimes a third stage or a limiter for
  the last 1-3 dB; parallel compression for density.
- **De-esser:** 5-9 kHz (female often higher), 3-8 dB on the s peaks, after compression (or both before and after);
  stronger on doubles.
- **EQ (tonal, after compression):** presence +1-4 dB at 2-5 kHz; air shelf +2-6 dB from 10-12 kHz up; the de-esser
  must follow any air boost or be placed to catch it.
- **Saturation:** gentle tape or tube, for density.
- **Pitch correction:** standard but usually transparent. Melodyne note-by-note (pitch center 60-100 %, modulation
  kept 70-100 % so the vibrato stays, drift reduced 20-60 %), or Auto-Tune with retune 20-50 ms, humanize up, flex
  moderate. Modern country, CCM, K-pop: tight but not robotic (#57, #125, #131, #150). The listener "hears" it only as
  polish.
- **Effects:** short plate or room 0.6-1.5 s, pre-delay 20-80 ms, return 12-20 dB under; quarter-note or eighth delays,
  filtered (HPF 300-600 Hz, LPF 4-8 kHz), ducked under the voice; throws on line ends; doubles on the chorus 6-10 dB
  under the lead or as a matched pair; harmonies 6-12 dB under, panned; ballads (#108, #130) much wetter (hall 2-3 s).
- **Perceived dynamics:** the lead's short-term loudness spans perhaps 3-8 LU over the song (to check); verse vs
  chorus is made by breath vs belt, by doubles and by the arrangement.

##### B7. Hip hop, trap, melodic rap, reggaeton, Afrobeats, dancehall, grime, drill (styles 116, 118-121, 190, 245)
- **Microphone:** condenser at 5-15 cm in a booth; on stage dynamics, often cupped.
- **EQ:** HPF 80-120 Hz; mud cut; strong presence (2-5 kHz +3-6 dB); air.
- **Compression:** heavy, 8-15 dB, fast; the voice nearly constant in level; de-essing strong.
- **Pitch correction:** rap (#118, #121): none or light. Melodic rap, trap, reggaeton, Afrobeats: Auto-Tune in the
  tracking chain (the artist hears it), retune 0-15 ms, humanize low, the key set per song; the corrector is part of
  the performance (#119, #120). Breaths and fry pass through untracked (SingingBreathing.md is right).
- **Effects:** dry lead with doubles on punchlines and ad-libs panned and filtered; melodic styles add reverb and
  delay throws; dancehall live (#116) through sound-system echo.

##### B8. Electronic, hyperpop, EDM toplines, vocaloid (styles 112-113, 135, 107)
- **Microphone:** close condenser; the take is raw material.
- **Processing:** hard Auto-Tune (retune 0 ms), formant and pitch shifting (hyperpop: several semitones of formant
  shift, octave layers), vocal chops (syllables cut, pitched and rhythmically repeated), sidechain ducking to the kick,
  clipping and distortion, ping-pong delays and long reverbs on drops; vocoders and talk boxes (#107).
- **Perceived dynamics:** none in level; everything by arrangement.

##### B9. Musical theater and cabaret (styles 136-143, 24)
- **Microphone:** miniature omni at the hairline or forehead, about 10-15 cm from the mouth, or on an ear boom closer
  (pop/rock musicals). Off-axis above the mouth: presence must be restored by EQ. Legit originally unamplified; Weimar
  cabaret dry and close.
- **EQ:** HPF 100-150 Hz (body-mic rumble, clothing); presence +2-5 dB at 3-5 kHz for diction; a narrow cut on the
  costume-friction or chest resonance if needed.
- **Compression:** 3:1-4:1, 3-8 dB on belts, the operator riding every line by hand; de-essing.
- **Pitch correction:** none live; cast recordings lightly (#137, #138; to check per production).
- **Effects:** short plate or hall (0.8-1.5 s) for ballads; dry dialogue; delay throws in rock numbers.
- **Perceived dynamics:** the belt's "money note" is heard by timbre; the board holds its level (#137).

##### B10. Country, bluegrass, Americana, old-time (styles 148-153)
- **Microphone:** Nashville: LDC 15-20 cm, pop filter; bluegrass: one large-diaphragm condenser (or ribbon) at center,
  the band moving in and out (30-60 cm for voices); Americana: vintage condensers or ribbons, bleed accepted.
- **Compression:** modern country 6-10 dB; bluegrass light (2-4 dB); Americana moderate, tape.
- **Pitch correction:** modern country yes (transparent to slightly audible); bluegrass and Americana no.
- **Effects:** honky-tonk slapback; Nashville Sound chamber reverb; modern country short plate, doubles in choruses.

##### B11. Amplified art traditions (Hindustani, Carnatic, ghazal, qawwali, tarab, mawwal, Persian avaz, Turkish makam, mugham, shashmaqam; styles 192-216)
- **Microphone:** condenser on a short stand at 20-60 cm before a seated singer; singers lean back on climaxes (#192,
  #193, #208); separate mics for tabla, tanpura, oud, qanun.
- **EQ:** HPF 60-100 Hz; little else. Overtone and tanpura bands kept (#209, #211).
- **Compression:** light in recordings (2-4 dB); PA in concert may compress more.
- **Pitch correction:** never. A chromatic corrector would erase shruti, koma and maqam steps.
- **Effects:** moderate hall reverb (1.2-2 s); Egyptian and Lebanese records generous echo chambers (#193); audience
  responses left in (#192, #196, #214). Shrine PA horns distorted (#215): a live-sound marker.

##### B12. "Echo" popular traditions (enka, trot, arabesk, laïko, khaleeji, dangdut, luk thung, mor lam, cải lương, raï, taarab, Ethiopian pop, huayno; styles 166, 187, 195, 198, 201, 228, 233, 236-239, 254-255)
- **Microphone:** handheld dynamic or condenser close (5-15 cm), held as stagecraft (enka, trot), pulled away on belts.
- **EQ:** bright; HPF 100-150 Hz; often a forward presence and some PA-like harshness on regional recordings.
- **Compression:** firm, 6-12 dB.
- **Pitch correction:** modern productions tuned, often audibly (koplo, khaleeji, raï, laïko, modern trot); older ones
  not. Note: some Arabic-world correction is set to scales that include quarter tones (to check: whether commonly
  done); otherwise the maqam's neutral intervals are bent to the nearest semitone and the result is a hybrid sound in its own right.
- **Effects:** the reverb and echo are the style: long plate or hall 2-4 s plus a tempo-related echo or multi-tap
  (about 150-400 ms), returns only 4-10 dB under the voice; "wet" here means really wet.

##### B13. Unamplified and field traditions (sean-nós, ballads, joik, runo, lament, dengbêj, katajjaq, pygmy polyphony, kecak, songlines; styles 144-147, 155-160, 203, 205, 207, 227, 242, 258-267)
- **Microphone:** one mic or a pair at arm's length to a few meters, mono field recordings for archives.
- **EQ, compression, correction:** none. Ambience (outdoors, kitchen, forest) is part of the record.
- **Effects:** none; modern fusion versions add reverb and electronics (#158, #267), which is a separate style.

##### B14. Lo-fi, telephone and era media (as effects in any modern style)
- **Telephone/radio:** band-pass about 300-3400 Hz (harder: 500-3000 Hz), some saturation; **acoustic horn era:**
  narrow band (roughly 200-3000 Hz, to check), the singer's level changes acting through distance; **tape and vinyl:**
  wow, flutter, hiss, crackle (#114 trip-hop, #111 bedroom pop); **amp re-amping** (#103).

#### C. Pitch correction: how real correctors behave, and what the singer needs

**How a real corrector works.** It tracks f0 (fails on aperiodic signals), picks a target from a scale or a drawn
note, and moves the pitch toward it with a time constant (retune speed), by resampling or by a pitch-synchronous
method, usually with optional formant preservation. Melodyne first segments the audio into notes ("blobs"), each with a
pitch center, a modulation (vibrato) and a drift (slow wander), and lets each be scaled separately; transitions between
notes are kept and can be shortened.

**What happens to the parts of a sung line:**
- **Vibrato.** Auto-Tune at retune 0 ms removes it; if the vibrato's extent crosses the midpoint to the next scale
  note (about ±50 cents in chromatic mode, more in a diatonic scale), the output flips between notes at the vibrato
  rate: a warble or trill, a known artifact. At 20-50 ms with humanize, long notes keep a reduced vibrato (my
  experience: depth roughly halved at 20 ms; to check). Melodyne's pitch center leaves the vibrato intact; its
  modulation control scales it.
- **Scoops.** Hard tune turns a scoop into an instant step from the lower note (the scoop's lower part may be held as
  a short note). Medium speeds shorten and steepen it. Melodyne keeps it or shortens it by the transition tool.
- **Falls and glides.** Hard tune turns them into a staircase of scale steps: the "stair-step" fall of trap ad-libs and
  T-Pain-style melismas (SingingTechniques.md's "melisma turned into stepped glides" is right).
- **Register breaks and flips.** The pitch jump becomes instantaneous; the timbre change stays. Yodels under hard tune
  sound like a synthesizer switching patches.
- **Noise, fry, growl, whisper, overtone singing.** The tracker fails or locks on a wrong period: glitchy pitch jumps,
  roughness, "robot" crackle. Breaths pass through unprocessed. Fry tails under hard tune give a characteristic
  gargle. Overtone singing confuses the tracker (it may lock onto the whistle).
- **Formants.** Small corrections (under a semitone) change formants negligibly even without preservation; large
  shifts without preservation give the "chipmunk" or "giant" (hyperpop uses it on purpose).
- **Consonants and onsets.** Clean, periodic onsets track; breathy or glottal-fry onsets delay the lock by a few tens of
  ms, so hard-tuned singers learn to start notes cleanly (SingingBreathing.md is right).

**What the singer needs to imitate a corrected voice from inside the model** (cheaper and cleaner than a post
process, because pajupilli controls f0 directly): a correction stage on the f0 target, with parameters (retune time
constant, humanize threshold for long notes, flex range left uncorrected, vibrato depth scale, scale and key including
microtonal scales, transition time). This gives transparent correction and the clean part of hard tune. It will lack
the artifacts that make hard tune recognizable (the warble at vibrato crossings, the tracker's glitches on fry and
noise, the grain of the resynthesis at step changes). For the styles where the effect is the identity (B7, B8, B12),
a post-process resynthesizing corrector on the dry stem, with a real tracker, is the faithful route (EN13). Zita-AT1
(Fons Adriaensen) and its LV2 port x42-autotune are open-source correctors that could serve as references (to check
their behavior against Auto-Tune's).

**What the singer needs to be correctable by a real plug-in afterwards:** a dry mono stem (EN7); a periodic source on
sung notes (HT1) so trackers lock; clean note onsets; no noise or modulation between harmonics that a tracker would
misread as a period change; consonants not overlapping the vowel's pitch more than a real singer's do.

**Where correction is a style marker and where it is invisible:**
- Marker (audible, required): EDM toplines, hyperpop, melodic rap, trap, reggaeton, Afrobeats, mahraganat, modern raï,
  dangdut koplo, sertanejo universitário, modern dancehall, Cher-style pop effects, Bon Iver-style processed choirs.
- Invisible (present, must not be heard): contemporary pop, R&B, CCM, K-pop, J-pop, Latin pop, modern country, cast
  albums, power metal, metalcore cleans, adult contemporary.
- Absent (must not be applied): all classical, choral, chant, jazz (classic), blues, folk and field traditions, all
  microtonal and just-tuned traditions, Americana, bluegrass, indie that keeps "audible pitch wobble" (#103).

#### D. The dynamics after the chain (for S1)

| family | singer's source range (S1) | what survives as level (approx., to check) | what carries the rest |
|---|---|---|---|
| Lied, opera, oratorio (B1) | 30-40 dB | 20-30 dB | timbre, the room's reverberant share |
| choral, chant (B2) | 15-30 dB | most of it | blend, the room |
| crooning, jazz ballad (B3) | 15-25 dB (pp-mf) | 8-15 dB | breath, proximity, vibrato tails |
| rock, metal (B5) | 20-30 dB | 4-8 dB | register, grit, doubling |
| contemporary pop (B6) | 25-40 dB | 3-8 dB | air vs belt, doubles, arrangement |
| rap, trap, EDM (B7, B8) | 10-20 dB | 0-4 dB | delivery, ad-libs, arrangement |
| musical theater belt (B9) | 25-35 dB | 6-12 dB | the belt's timbre, the operator's rides |
| amplified art traditions (B11) | 25-35 dB | 15-25 dB | the singer's own distance from the mic |

Consequences for the requirements:
- **S1's 37 dB stays a requirement of the voice** in every family: a compressor reacts to the input's level, and
  the breath and noise floor are lifted in proportion to the gain reduction. A voice with only 11 dB of range would make
  a pop chain do nothing, and the "quiet verse" would sound like a turned-down loud verse.
- **But S1 is not sufficient**: in five of the eight families the listener hears dynamics mainly as timbre. The voice
  must change its spectrum, breathiness, register and consonant force with effort (S2), and that change must be
  recognizable after normalization (EN1).
- **The voice's level must be calibrated in absolute terms** (SPL at a fixed distance per effort), so the same
  compressor threshold works across songs and styles, as it does on a real singer in a session (EN9).

---

### Requirement candidates

Numbered EN1-EN20 (to avoid clashing with E1-E5). Each: the requirement, why, and a check.

**EN1. Dynamics recognizable at equal loudness.** After loudness normalization of each note (or 1 s segment), pp, mf
and ff remain distinguishable by spectrum alone.
*Why:* in pop, rock and theater the chain removes most of the level; the timbre is what is left (S2 made testable).
*Check:* render one sustained vowel at pp, mf, ff on three pitches; normalize to equal loudness (ITU-R BS.1770 or a
simple A-weighted RMS); the spectral balance (energy 2-5 kHz minus 0.1-1 kHz) must rise monotonically with the mark,
by a total in the range real voices show (I would expect 10-20 dB from pp to ff; to check against recorded singers, e.g.
VocalSet's forte and piano takes, to check that the dataset has them). A blind listening ABX on normalized pairs should
identify the louder mark.

**EN2. A near-field microphone model.** The singer can be captured by a close microphone with distance, angle, polar
pattern (omni, cardioid, figure-8) and proximity effect, as a physical near-field (spherical-wave) response, not as a
far-field EQ.
*Why:* crooning, jazz ballads, bossa, R&B, pop whisper, rap, enka and trot depend on it (B3, B6, B7, B12).
*Check:* a pink-noise point source at 5, 10, 30, 100 cm: the cardioid's low-frequency rise against the omni matches
the theoretical gradient response within 1 dB over 50-500 Hz; level change with distance matches inverse square within
1 dB beyond 5 cm.

**EN3. Working the microphone as a singer's control.** The singer's distance to the microphone is a planned control
(per phrase or per note), chosen by the style and the effort: closer for intimate lines, back on belts and climaxes.
*Why:* it is a style-defining technique in at least 15 styles (Observations item 4), and it is the singer's own
compressor.
*Check:* in a crooning or gospel render, the logged distance correlates negatively with the effort; the captured
level range is narrower than the source range by the expected inverse-square amount (e.g. 5 to 20 cm: about 12 dB),
while the proximity bass falls on the loud notes.

**EN4. Plosive wind.** On-axis within about 30 cm, plosives and strong breath releases produce a low-frequency air
thump at a directional or omni capsule, reduced by a pop-filter option and by angle.
*Why:* without it, close-mic renders are cleaner than any real vocal, and the pop filter and mic angle (standard
studio choices) do nothing.
*Check:* a "p" at 5 cm on axis gives a burst below 150 Hz at least 10 dB over the following vowel's level in that band
(to check: real figures vary widely); with the pop-filter option or a 30 degree angle, the burst falls by 15 dB or
more.

**EN5. Sibilance at realistic level and directivity.** /s ʃ z/ and other fricatives have real-voice spectra (main
energy about 4-10 kHz for /s/), levels relative to the vowels as in recorded singing, and stronger forward beaming
than the vowels.
*Why:* a de-esser must act on the synthesized voice as on a real one; compression and air EQ raise sibilants; doubles
need their sibilants trimmed.
*Check:* in a test text, the /s/ peak in the 5-9 kHz band relative to the neighboring vowels' level in the same band
lies within the range measured on reference vocals (calibrate from two or three dry vocal stems; to check the figure);
at 90 degrees off axis, the /s/ drops by more dB than the vowel.

**EN6. Breath, mouth and lip sounds as separate components.** Inhalations, exhalations at releases, lip parting and
mild tongue clicks are produced at realistic levels with their own spectra, controllable per style (pop and bossa:
present; classical: inhalation quiet and low).
*Why:* close-mic styles sound sterile without them (H25); the compressor lifts them exactly as on a real singer; B1-B3
already ask for audible but quiet breaths.
*Check:* in a close-mic render (10 cm), an intake before a phrase sits 15-30 dB under the phrase's sung peak before
compression (to check against real stems); after a pop chain of 10 dB GR, it rises by roughly the GR. In a classical
render at 2 m, intakes are 30 dB or more under the phrase.

**EN7. A dry vocal stem.** Every render can write the lead (and each harmony or double) as a dry, mono, 48 kHz stem at
the close microphone, plus the room or reverb as separate stereo stems; the sum of the stems reproduces the mix.
*Why:* real-world processing, external correction, debugging and listening rounds all need it.
*Check:* stems exist; the stem sum against the mix is under -60 dB (to the extent the mix is linear).

**EN8. The chain's order.** Voice, then microphone, then the vocal channel (HPF, EQ, compression, de-esser, optional
correction, saturation), then sends to reverb and delay. Compression never acts on the room's output. The singer's
floating room (Y3) is fed from the channel's output.
*Why:* compressing after the room pumps the reverb (H24); the reverb must be fed from the controlled signal.
*Check:* in a render with the channel at 10 dB GR, the reverb tail after a phrase ends decays smoothly (no rise of the
tail after the voice stops); compare the tail's envelope with and without compression: same decay slope within 1 dB/s.

**EN9. Absolute level calibration of the voice.** The voice's SPL at 1 m (or at the microphone) per effort and pitch
follows a voice range profile for the chosen voice type, in physical units.
*Why:* compressor thresholds, preamp gain and the noise floors behave as in a session only if the input level is real;
the same chain then fits every song.
*Check:* the rendered phonetogram (SPL at 30 cm or 1 m over pitch, softest and loudest) lies within published voice
range profile envelopes for trained singers of that type (to check the source; S1 already cites one).

**EN10. Lombard response.** When the accompaniment's level in 0.5-4 kHz rises, the singer's effort, brightness and
twang rise by a style-dependent amount (strong in rock, gospel and folk outdoors; small in classical, which projects
by the singer's formant; small with in-ear monitoring).
*Why:* real singers in a loud band are louder and brighter without being told; a constant-effort voice under a rising
band sounds pasted in.
*Check:* the same line rendered over a quiet and a loud band (10 dB louder): the singer's level rises by a measurable
amount (roughly 2-5 dB, to check) and the 2-4 kHz band by more than the overall level.

**EN11. Balance as a measured quantity (Y4 made testable).** The voice is neither masked nor isolated: in the band
where words live (about 1-4 kHz), the voice's level exceeds the accompaniment's by a style-dependent margin most of
the time.
*Why:* "in front, never covered and never sticking out" needs a number to be checked across songs.
*Check:* from the stems, compute per 100 ms frame the voice-to-accompaniment ratio in 1-4 kHz; for pop, at least 90 %
of sung frames above 0 dB and the median within a style range (e.g. +3 to +10 dB; to check by measuring commercial
stems if available); for opera with orchestra, the singer's formant band 2.5-3.5 kHz above the orchestra at fortes.
Integrated loudness of the vocal stem against the instrumental stem as a second figure (pop: often within about ±3 LU;
to check).

**EN12. Correction modes as a choice of the style.** Three modes: none (default for classical, jazz, folk, microtonal),
transparent (pop, country, CCM, K-pop), effect (trap, melodic rap, EDM, hyperpop, mahraganat). The director picks by
style and era.
*Why:* correction is a style marker in some families, invisible in others, forbidden in others (Section C).
*Check:* a table maps every style in SingingVoiceProfiles.md to a mode; a test asserts no style in "none" renders with
correction on.

**EN13. Hard-tune fidelity.** In effect mode, the rendered voice shows the corrector's behavior: f0 transitions between
notes under about 10 ms, vibrato removed on held notes, falls rendered as scale staircases, the warble when a held
note's natural vibrato crosses a scale midpoint, breaths and fry passing untuned.
*Why:* listeners know the sound; an f0 that is merely quantized without the artifacts sounds like a different effect.
*Check:* compare f0 tracks and spectrograms with the same line through a real hard-tune corrector (Auto-Tune if the
owner has one, else Zita-AT1 / x42-autotune as an open reference): transition times within ±5 ms, stair-step count on a
fall the same, warble present on the same notes.

**EN14. Transparent correction fidelity.** In transparent mode, note centers are pulled toward the target, vibrato
keeps 70-100 % of its depth, slow drift is reduced, scoops and transitions are kept or shortened, never removed.
*Why:* this is Melodyne's usual "invisible" setting; anything harder turns a pop ballad into a T-Pain record.
*Check:* note-center error distribution narrows (e.g. its standard deviation halves) while vibrato extent on long notes
changes by under 30 %.

**EN15. Microtonal safety.** Any correction uses the piece's tuning (maqam steps, shruti, just intervals, the alphorn
fa) as its scale, or is off. A chromatic scale is never applied to a style marked microtonal.
*Why:* H27; the documents list a dozen styles where correction would destroy the tuning.
*Check:* render a maqam rast line with correction in transparent mode: the neutral third stays within 10 cents of its
target, not pulled to a semitone.

**EN16. Doubles and stacks as performances.** A double is a second rendering of the line by the same voice with its own
micro-timing (syllable onsets differing by roughly 5-30 ms), its own small pitch deviations (a few cents), independent
vibrato phase, and its sibilants and hard consonants reduced 6-12 dB (or removed) so only the lead's land. Harmonies
likewise. ADT, chorus and pitch-shifted copies are separate effects.
*Why:* doubling is standard in pop, rock, metal, R&B and many world-pop styles; a copy phases.
*Check:* the cross-correlation between lead and double over a phrase peaks below 0.9 (a copy gives about 1.0); onset
differences have a spread in the stated range; the double's /s/ peaks are at least 6 dB lower relative to its vowels
than the lead's. (Each double draws its variation from its own stream in src/streams.h; "alike" only where a double
is meant to repeat.)

**EN17. Era and medium as explicit choices.** For styles whose sound changed with the era (#150, #165, #186, #57 and
others), the era is a parameter, and each era brings its capture (horn, ribbon, tape, digital) and processing.
*Why:* aspect 23 often lists two incompatible sounds in one line; an average is neither.
*Check:* the style table in round 2 gives each style one or more named eras with a chain preset each.

**EN18. Reverb and delay sends specified in measurable terms.** For each family: reverb type, decay, pre-delay, return
level relative to the dry voice, filtering of the return; delay times as note values or ms, feedback, ducking.
*Why:* "moderate" and "generous" are not buildable; the B12 styles are defined by their wetness.
*Check:* for each preset, the rendered direct-to-reverberant ratio of the vocal (dry stem vs reverb stem energy over a
phrase) lies in the family's range (e.g. pop -12 to -20 dB reverb under dry; enka/arabesk -4 to -10 dB; classical as
the room gives).

**EN19. A processability test.** The singer's dry stem, put through a fixed reference pop chain (HPF, compressor,
de-esser, presence EQ, short plate) set once on a real dry vocal, should behave like the real vocal: similar gain
reduction distribution, similar de-esser activity, no new artifacts (pumping, ringing, clicks), breaths lifted
similarly.
*Why:* the strongest single check that the voice is "engineerable": it tests EN4-EN6, EN9 and S7 at once.
*Check:* compare the histograms of GR (median within 2 dB), the fraction of frames in which the de-esser acts (within
a factor of 2), and the breath-to-phrase ratio after the chain, against one or two reference stems the owner has
rights to use. Open-source tools suffice (LSP or Calf compressors, ffmpeg ebur128 for loudness and LRA).

**EN20. Directivity as the singer turns.** The voice radiates with frequency-dependent directivity, and the singer's
facing (toward the audience, the microphone, the other singers, the ceiling) is a control, so a turn changes the high
band at a close mic and the direct-to-reverberant ratio in a hall.
*Why:* opera singers turning upstage, choir singers in a circle (#42, #170), the hollow square (#56), body mics vs a
fixed stand mic; the project already turns its winds (memory: "winds move in the room").
*Check:* rotate the singer 0-90-180 degrees in front of a mic at 1 m: the 2-8 kHz band falls by roughly 5-10 dB at 90
degrees and 15-20 dB at 180 degrees while the 100-500 Hz band changes by under 3 dB (to check against Monson et al.
2012).

---

### Test material

Commercial recordings the owner can buy or stream, for listening and for measuring where a stem or a clean passage
exists. Each with what to listen for. Where a detail is from memory and not certain, it says (to check).

**Classical**
- Schubert, Winterreise, Fischer-Dieskau and Gerald Moore (EMI 1962 or DG 1971): the singer's real pp against the
  piano at recital-room distance; how close the spot is; the room's share at pp. Reference for S1 and EN11 in Lied.
- Strauss, Four Last Songs, Schwarzkopf, Szell (EMI 1965): the voice over a full orchestra without compression; where
  the singer's formant band carries.
- Allegri, Miserere, The Tallis Scholars (Gimell, 1980): the high treble line in a church; the room as the mix (B2).

**Jazz and crooning**
- Frank Sinatra, "In the Wee Small Hours" (Capitol, 1955): close mic warmth, chamber reverb, the vibrato only at the
  tails, how little the level changes between phrases (B3, EN2, EN3).
- Chet Baker, "My Funny Valentine" (Chet Baker Sings, 1954): straight, soft, near; nothing processed.
- Stan Getz and João Gilberto, "The Girl from Ipanema" (Getz/Gilberto, 1964): Astrud Gilberto's close, unforced voice;
  the breaths and lip sounds as part of the intimacy (EN6).

**Vintage and rock**
- Elvis Presley, "Mystery Train" or "Blue Moon of Kentucky" (Sun, 1954-55): slapback time and level (B4).
- The Beatles, "Tomorrow Never Knows" (1966): the voice through a rotating speaker; ADT elsewhere on Revolver.
- Marvin Gaye, "What's Going On" (1971): two lead takes against each other (a real double that is not a copy; EN16).
- Nirvana, "Smells Like Teen Spirit" (1991): dry verse vs doubled screamed chorus; the quiet-loud contrast heard in the
  voice (B5, table D).
- Queen, "Bohemian Rhapsody" (1975): stacked overdubs as a choir.

**Pop and R&B**
- Whitney Houston, "I Will Always Love You" (1992): the unaccompanied opening vs the belted climax; how the
  compressor narrows the level while the timbre carries the drama (EN1, table D).
- Adele, "Someone Like You" (2011): piano and voice, a modern chain kept light; breath kept.
- Billie Eilish, "when the party's over" (2018): whisper-close, breath and mouth detail, de-essing, stacked soft
  harmonies (EN5, EN6, EN16).
- Michael Jackson, "Billie Jean" (1982): dry close lead, doubles and layered ad-libs placed in the stereo field.

**Pitch correction as an effect**
- Cher, "Believe" (1998): the first famous hard-tune; listen to the held notes' warble and stepped transitions (EN13).
- T-Pain, "Buy U a Drank" (2007): melismas as staircases, breaths raw between corrected notes.
- Kanye West, "Heartless" (808s & Heartbreak, 2008): hard tune on a sung lament; cracks exaggerated.
- Bon Iver, "Woods" (2009): stacked hard-tuned voices as a choir.
- 100 gecs, "money machine" (2019): formant and pitch shift, clipping (B8).

**Hip hop**
- Nas, "N.Y. State of Mind" (1994): dry, loud, intelligible voice on top of the beat (B7).
- Kendrick Lamar, "HUMBLE." (2017): modern rap chain; doubles on accents.

**Country and theater**
- Patsy Cline, "Crazy" (1961): the Nashville Sound chamber reverb and close voice.
- Dolly Parton, "Jolene" (1973): bright, dry-ish, every word clear.
- Idina Menzel, "Defying Gravity" (Wicked, original Broadway cast recording, 2003): the belt's money note held by
  the board; body-mic presence (B9).

**Traditions**
- Umm Kulthum, "Enta Omri" (live, 1964): the singer at a distance from the mics, hall reverb, audience left in (B11).
- Nusrat Fateh Ali Khan, a live qawwali recording: lead, chorus, claps, harmonium; reverb; no correction.
- Le Mystère des Voix Bulgares (the 1975 Cellier LP, reissued 1986): close dry choir plus added reverb; beating seconds
  (B2, EN15).
- Huun-Huur-Tu, "Sixty Horses in My Herd" (1993): the overtone band kept clear; a tracker's hard case (Section C).
- Amália Rodrigues, a classic studio fado (e.g. "Estranha forma de vida"): close, warm, every breath (B11/B13).
- An enka classic by Misora Hibari or Ishikawa Sayuri (e.g. "Tsugaru Kaikyō Fuyugeshiki", 1977): the "enka echo"
  wetness (B12, EN18).
- Khaled, "Didi" (1992): raï with heavy reverb and echo, before Auto-Tune.

**What to measure on them (where a clean passage exists):** short-term loudness of the voice over verse and chorus
(ffmpeg ebur128 on isolated a cappella passages or official stems); spectral balance 2-5 kHz vs 0.1-1 kHz at soft and
loud passages (EN1); reverb return level and decay by ear and by the tail after a cutoff (EN18); breath-to-phrase level
(EN6); f0 tracks of held notes for vibrato under correction (EN13, EN14).

**Test material pajupilli should render** (each a pair or set for the owner, per the listening-round rules):
1. One phrase of a Lied at pp and ff, captured at the spot (1.5 m) and the main pair: S1 and EN11 in the classical
   chain.
2. The same pop verse and chorus through no chain and through the reference chain (EN19), with the singer's distance
   working (EN3) and fixed: does the chorus sound louder at equal loudness (EN1)?
3. A crooner line at 5, 15 and 40 cm with a cardioid and a ribbon (EN2).
4. "Peter Piper picked..." and a sibilant-rich line at 10 cm on axis, with and without the pop filter, at 0 and 30
   degrees (EN4, EN5).
5. A held note with a 5.5 Hz, ±60 cent vibrato, a scoop, a fall and a yodel flip, through none, transparent and
   effect correction (EN13, EN14), and the same dry stem through an external corrector for comparison.
6. A lead and its double, rendered as a second performance and as a copy (EN16).
7. A maqam rast line with transparent correction set to the maqam and to chromatic (EN15: only the first is allowed).
8. A singer turning from the mic and back during a held note (EN20).
9. The same line wet in the enka/arabesk preset and dry in the rap preset (EN18).

## The voice at the microphone and pitch correction: a sound engineer's review (part 2)

Scope of this part: what a synthesized voice must put out so that the usual vocal engineering works on it (breaths,
plosives, sibilance, proximity, directivity, fry, distortion); how real pitch correction behaves on vibrato, scoops,
falls, breaks and noise, and how to imitate a corrected voice; how compression changes the dynamics a listener
perceives, and what that means for S1 (the 37 dB range). Read: SingerRequirements.md, SingingVibrato.md and
SingingBreathing.md styles 59-143 (jazz, popular, theater), SingingVoiceProfiles.md aspects 21-23 for the same styles,
PracticingSinging.md, and, read-only, src/jazzsinger.*, src/bandroom.*, src/choir.cc (setLeadFeed, projectChoir),
src/performer.cc (projectOn), src/puhuja/puhuja.h.

Numbers marked "(to check)" are from my working memory of studio practice and published measurements and should be
verified before they become tests. No source is cited that I have not named plainly.

### Observations

#### What the singer's chain does today (from the code)

- **The lead singer is a point source in a choir seat** (Ensemble::setLeadFeed, src/choir.cc:1100), with a "near
  microphone" share 6 dB over what the main microphones hear of it (PJ_SINGER_NEAR_DB). There is no microphone model:
  no polar pattern, no distance, no proximity effect, no angle.
- **No directivity for the lead singer** (to check). The beam and the phrase-by-phrase turning (Tube::beamOn,
  Performer::projectOn) exist for the synth leads (GM 81-88) and the choir's women (Ensemble::projectChoir), not, as far
  as I can read, for the fed lead voice. The machinery the owner already approved for "turning leads" is the right
  machinery for the singer.
- **One compressor for every style:** 2:1 above -18 dB on an RMS detector, 20 ms in, 0.3 s out, with make-up gain
  (src/jazzsinger.cc around line 2300). It runs before the near microphone and before the room, so the hall hears a
  compressed singer. For a pop record that is the right order (the reverb send comes after the vocal chain). For a
  Lied in a hall it is not: the hall hears the real voice, and a classical engineer would not compress the voice
  going into the room.
- **The dynamics measurement may include the compressor** (to check, and important). PracticingSinging.md 1 measured
  11-12 dB from pppp to ffff on the rendered output, and attributes the shortfall to the velocity map and to the folds.
  The code comment says a usual note sits near -13 dB on the compressor's scale, 5 dB above its -18 dB threshold, so
  everything from about mp up is squeezed 2:1. That alone could turn a 20 dB source range into 13-14 dB, and it would
  make the loud end look flat (f = ff, fff = ffff), which is what the table shows. Re-measure with PJ_SINGER_COMP=1
  before practicing the folds against S1. PJ_SINGER_DUMP is taken after the compressor and the fader, so a
  pre-compressor dump is needed for any S1 test.
- **Breath intakes exist and are levelled by hand:** the inhale before a phrase is raised 18 dB (women) or 12 dB (men)
  over what the level mapping left of it. By the comment, that puts it about 24-26 dB under the first vowel (my
  arithmetic from the comment's numbers, to check). Behind a 2:1 compressor whose threshold the breath never reaches,
  the breath comes up relative to the voice by half the voice's gain reduction. The approved level is therefore an
  after-compression level: changing the compressor will change how loud the breaths sound.
- **The rooms:** the band room (studio, small hall, hall, by tempo and gentleness) and the singer's room up to twice the
  band's volume, with the microphones moved out to keep the share of direct sound (src/bandroom.cc singerRoom,
  widerRoom). The owner approved it ("is good", keep). In engineering terms it is a dedicated vocal reverb whose size
  follows the tempo, which is what mixers do. Keep it; the only engineering note is about the direct-to-reverberant
  ratio (requirement M17).
- **puhuja already has the raw material** an engineer cares about: glottal breath noise, constriction noise with
  stop puffs (aspBurst), an inhale with noise, creak (0..1), a phrase-end voice-quality envelope, lip radiation. What
  it lacks for the microphone is the near field: the mouth's airflow as a jet (plosives into a close microphone), the
  radiation pattern, and an output split so that the engineer's moves (de-essing, breath editing) can be imitated
  without touching the voice.

#### What the documents get right

- **The microphone created styles,** and the documents say so where it matters: crooning (65), cool jazz and bossa nova
  (69, 72), the singer-songwriter (88), bedroom pop (111), trip-hop (114), spoken word (122). The vibrato document's
  point that at the microphone "vibrato became a final caress" (65) is exactly right, and it is a requirement on the
  singer, not on the mix: a close-miked style needs a straight, quiet core.
- **Compression lifts breaths** (SingingBreathing 80-82, 84, 90, 94, 110, 118, 143): correct, and the documents also get
  right that editors then keep, lower, move or remove them, by style. The breath is a material in pop (82: "sung,
  recorded and processed").
- **Hard tune does not touch unvoiced sound** (113, 119): correct, and audibly part of those styles (raw breaths
  between robotic notes).
- **Hard tune turns small wavers into steps** (113) and a wide vibrato into "audible warbles" (112), and a note outside
  the set scale into a "break" (119): all correct.
- **Barbershop must not be corrected to a 12-tone grid** (142): correct, and the point generalizes (see "Missing").
- **The cast-album split** (136 legit: no correction; 138 pop/rock musical: light Auto-Tune) is close to practice,
  though see the doubt below.
- **Slapback** at 80-150 ms on Sun records (85, 86), ADT from Abbey Road in 1966 (87), the Leslie on Lennon's voice
  (87, 89), Singers Unlimited's overdubbed stacks (75), the gated and digital reverbs of the 1980s (101, 107, 108):
  correct as history and as sound.
- **The beatboxer cups a dynamic microphone for proximity bass** (143), death-metal growlers cup too (97): correct.
  Cupping also makes the cardioid nearly omni and adds a honky resonance, which is part of the sound.

#### What is naive, thin or doubtful

- **Y15's attack time.** "A fast peak catcher (FET, 2-4 dB) ... attack 15-40 ms to let a consonant's transient
  through" mixes two stages. An FET peak catcher (1176 type) attacks in tens to hundreds of microseconds; its job is
  to catch the consonant and the shout. The slower attack (10-40 ms) belongs to the leveling stage or to a VCA used
  for punch. An opto (LA-2A type) has a fixed attack of about 10 ms and a two-stage, program-dependent release (about
  60 ms for the first half, then up to seconds). (to check exact figures)
- **Y15 omits the largest part of how a pop vocal is leveled:** clip-gain riding before any compressor (each word or
  phrase brought to within a few dB), and fader automation after it. Compressors do the last few dB. A chain that
  relies on compressors alone for a 30-40 dB voice sounds pumped and grainy.
- **Y15 says breath intakes are "taken silently or used as groove".** A singer does not take silent breaths for the
  compressor's sake; the editor handles them. The singer should breathe as the music lets it (B1-B3), and the breath
  treatment belongs to the chain, per style.
- **"Pitch correction transparent / subtle / standard"** appears in many profiles (82, 109, 110, 124-126, 130-133)
  without saying what it does to the voice. Transparent correction centers sustained notes and leaves vibrato,
  scoops and transitions. Its audible trace is a pitch centered more exactly than any human sustains, and a vibrato
  whose center no longer drifts. That is a requirement on P1 (how centered) and P3 (what the vibrato is around), not
  only a mix note.
- **Legit musical theater "no pitch correction" (136):** true live. On cast albums of the last two decades note-by-note
  correction is common across the board, legit or not (to check per album; it is rarely documented).
- **Contemporary musical theater belt "110 dB SPL at the mic" (137):** plausible for a belt measured at a hairline or
  boom position (to check). The more useful point for the singer: the body microphone is at a fixed distance, so the
  theater singer cannot "work the mic"; the operator rides the fader line by line instead.
- **Aspect 22 is mostly history** (what was used), aspect 23 a sketch of the mix. Neither says what the voice must
  contain for that chain to work. Example: "listeners expect breath and fry close" (110) is a requirement that the
  synthesized voice have breath and fry at realistic levels, which no requirement in SingerRequirements.md states.
- **The documents treat "close" as one thing.** A singer at 3 cm, 10 cm and 30 cm from a cardioid sounds like three
  different voices (bass, breath, plosives, room), and the styles differ along exactly that axis (bedroom pop and
  bossa nova 2-5 cm; pop lead 10-20 cm; legit theater 10-15 cm on the forehead; Lied spot microphone 1-2 m).
- **The singer's room for pop (Y3)** is described as size. For an engineer the decisive number is the lead's
  direct-to-reverberant ratio and the reverb's pre-delay, which decide whether the voice is "in front". The code keeps
  the share of direct sound when the room grows, which is the right instinct (M17 makes it measurable).

### Missing or wrong

1. **The compressor in the S1 measurement** (above). Until it is ruled out, the 11 dB finding may be half a chain
   artifact. S1 must be defined and measured before any dynamics processing, on the voice as radiated (see 2).
2. **S1 has no reference point.** "37 dB from ppp to fff" must say where: sound pressure at 1 m on axis, or radiated
   power. They differ, because a louder, brighter voice beams more (the highs are directional), so an on-axis close
   microphone sees a larger range than the room does. Proposal: S1 in on-axis SPL at 1 m in a free field (the
   phonetogram convention is 30 cm or 1 m on axis, to check which the literature uses for the 45 dB figure).
3. **What survives compression is timbre, not level.** In a pop mix the lead's short-term loudness varies a few dB
   over the song (perhaps 3-6 LU between the softest verse and the loudest chorus, to check on reference tracks). The
   listener still hears a whisper verse and a belted chorus, through: the source spectrum (the alpha ratio, the 2-4 kHz
   band, H1-H2), breathiness, vibrato extent, effort cues (pressed onsets, grit), proximity (more bass and more breath
   is "closer, softer"), and the arrangement. So for the compressed styles S2 (louder is brighter) and S3 (the
   character of the pp) carry the dynamics, and S1's range matters less. For the classical styles in a hall the
   reverse holds: no compression, S1 fully audible. The requirements should say which carries what per style family
   (M7).
4. **No microphone model** (pattern, distance, angle, proximity effect, near-field level). The style documents rely on
   "the microphone played" (Y13, Y16, 65, 122, 141), and the singer cannot play a microphone that does not exist.
5. **No directivity of the voice.** The voice is nearly omnidirectional below about 500 Hz and increasingly forward
   above 2 kHz; sibilants beam most. Without it: an off-axis microphone (a hairline omni, a choir's area microphone,
   the hall's mains) hears the same spectrum as a close on-axis one; turning to the band, to the audience, or down at
   the end of a phrase changes nothing; the room is excited with too much treble. Published measurements exist
   (Monson, Hunter, Story and others on horizontal directivity of speech and singing, JASA around 2012; Marshall and
   Meyer on singers' directivity; to check the exact references before quoting numbers).
6. **No plosive jet.** A "p" or "b" into a close microphone is not sound but air: the lip release sends a puff of
   flow forward that hits the diaphragm as a low-frequency thump (mostly under 150 Hz, often tens of dB over the
   voice's own low end at a few centimeters, on axis). Pop filters, angling the microphone, distance and a high-pass
   are the remedies, and their absence is a style marker (punk, lo-fi, bedroom pop). A voice rendered as radiated
   pressure only has no pops; the close-miked styles then sound "too clean" or, worse, a pop added afterwards sounds
   pasted.
7. **No split of the voice into what an editor sees.** Engineers act on breaths, sibilants, plosives and mouth noise
   separately (breath editing, de-essing, pop removal, clip gain per word). The singer should provide, beside its
   sound, the timeline of what is what (phonemes, breaths, voiced or not, the target pitch), and ideally the breath
   and the frication as separate channels, so a style's chain can treat them as an editor would.
8. **Pitch correction is not in the requirements at all.** It is a style marker in a dozen styles of the range
   59-143 and invisible in another dozen; it also defines what "in tune" means to a listener raised on corrected
   records (sustains centered within a few cents). See "Chains" and M10-M12.
9. **Correction against just tuning.** P8 asks for just intervals against the chord (the third 14 cents under equal
   temperament). A chromatic-grid corrector pulls every note back to equal temperament. If the singer imitates a
   transparently corrected pop voice, the target must be the singer's own intended pitch (just, or the maqam's), not
   the 12-tone grid, unless the style's sound is the grid (hard tune), and even then the grid's scale comes from the
   piece (blue notes, maqam). Barbershop (142) and a cappella in general: no correction toward the grid.
10. **Doubles are second performances.** Several styles rely on a double-tracked lead (84, 87, 89, 93, 94, 102, 105,
    110, the pop chorus). A double is the same singer singing again: different micro-timing (raw tens of ms, edited to
    within about 5-15 ms of the lead, to check), different small pitch deviations, often the breaths and the ends of
    the consonants edited out (one "s" only). Delaying and detuning a copy (ADT) is a different, named sound (87, 89).
    The requirements need both, and the double must be its own stream (src/streams.h), not an `.alike()` copy.
11. **Fry and grit versus saturation.** T10/T11 put fry and false-fold grit in the voice; the profiles also name tape
    saturation (91, 102, 105), a distorting microphone (61, 100), a guitar amp (103) and hyperpop clipping (113). These
    are the chain's, not the folds'. The requirements should keep them apart: a source that can grit, and a chain that
    can saturate, so that "Chicago blues: the singer shouts and the microphone distorts" is two effects.
12. **High-frequency content.** The pop chain adds an "air" shelf (+2 to +6 dB at 10-12 kHz and up). On a voice with
    little energy above 10 kHz that does nothing; on a voice whose top is numerical (aliasing, modulation noise) it
    exposes it as fizz. The synthesized voice needs a natural top: breath noise and harmonics to 16-20 kHz at real
    levels, and nothing else up there.
13. **The vibrato's amplitude side under compression.** Vibrato moves harmonics across the formants, so each harmonic
    swells and fades at the vibrato rate. A fast compressor flattens the overall level, not each harmonic, so the
    shimmer survives; but a slow-release compressor riding a wide vibrato can pump at the vibrato rate. Not a big
    issue, but a check (M7) should render a wide vibrato through the pop chain.
14. **De-essing presupposes realistic sibilants.** A de-esser at 5-9 kHz taking 3-8 dB off "s" is in every modern pop
    chain. If the voice's sibilants are too weak, the de-esser does nothing and the presence EQ makes the vowels harsh
    first; if too strong, they spit (H10). W3 says "no consonant louder than its vowels", which is right for broadband
    level but not for the band above 5 kHz, where a real "s" dominates. W3 needs a spectral clause (M5).
15. **Live amplified styles have constraints the studio lacks** (monitor feedback, the theater operator's line-by-line
    rides, wedges and in-ears changing how the singer pitches). For a renderer these matter only as sound: a live
    rock vocal is brighter, drier and less edited, with the band's bleed in the vocal microphone. If "live" is ever a
    setting, bleed is the defining element (the drums and guitars in the vocal microphone, 15-25 dB under the voice,
    to check).

### Chains by style family

Ranges, not recipes. "GR" is gain reduction. The order is the usual signal path. For pajupilli the useful reading is:
what each stage needs from the voice (right-hand notes), and which stages are the style's sound.

#### Classical: Lied, opera, oratorio, early music (styles 1-37, context for 136)

- **Microphone:** a main stereo pair or tree at 2-5 m (omnis or cardioids), a spot microphone on the singer at about
  1-2 m (large-diaphragm cardioid, slightly above mouth height), sometimes none. The spot is delayed to the mains and
  mixed 6-15 dB under them.
- **EQ:** high-pass at 40-80 Hz; otherwise within +-2 dB.
- **Compression:** none on the voice. A gentle 1-2 dB on the spot at most, or level automation on the spot. Any limiting
  is at mastering, on the whole.
- **Pitch correction:** none as a tool; correction is by splicing takes. Discreet note fixes exist in modern classical
  productions but are not admitted (to check).
- **Effects:** the hall itself; an added hall reverb of 1.8-2.6 s if the room is dry.
- **What it needs from the voice:** the full S1 range (it reaches the listener), the correct directivity (the mains are
  off-axis and far: they hear the radiated power and the room, not the on-axis beam), a breath that is quiet at 2 m.
- **For pajupilli:** no compressor before the hall (PJ_SINGER_COMP off for the classical styles), the near share
  modest (a spot, not a close microphone).

#### Jazz vocal: crooner, ballad, cool, standards, scat (64-75)

- **Microphone:** a large-diaphragm tube condenser (U47/U67 type) or a ribbon (RCA 44/77, Coles type), cardioid or
  figure-8, at 10-40 cm. Crooners and bossa singers work 5-15 cm and use the proximity effect; scat and swing singers
  stand back further with the horns. Live: a handheld dynamic.
- **EQ:** high-pass 60-80 Hz (men), 80-120 Hz (women), gentle; a small cut at 200-400 Hz where the proximity piles up;
  presence +1-3 dB at 3-5 kHz if any.
- **Compression:** opto or vari-mu, 2-5 dB GR, 3:1 or so, slow release. The ballad keeps 15-25 dB of its range
  (to check).
- **De-esser:** light or none (ribbons are soft on top already).
- **Pitch correction:** none traditionally; occasional discreet note fixes on modern releases (to check). Never
  audible.
- **Effects:** plate or chamber, 1.5-2.5 s, pre-delay 40-100 ms, send low enough that the voice stays dry and near.
  No doubling (Singers Unlimited's stacks are the exception, 75).
- **What it needs from the voice:** a straight, quiet core with a tail vibrato (65); breath and lip detail at close
  range (66, 69, 72 keep the small intakes); a near-field low end (proximity) that grows when the singer leans in for
  a whisper; sibilants that a ribbon renders soft, not missing.
- **For pajupilli:** today's 2:1 above -18 dB is about right for this family. The missing parts are the microphone's
  distance and proximity, and the singer's leaning in and out (M9).

#### Blues, early R&B, soul, rock and roll (59-61, 76, 79-80, 85-87)

- **Microphone:** dynamics and ribbons (and U47s at Motown and Abbey Road) at 5-30 cm; often the band in the same room,
  so bleed. Chicago blues and punk: the singer shouting into the grille, the preamp or the microphone distorting.
- **EQ and tone:** tape and console saturation; little corrective EQ; bright and mid-forward.
- **Compression:** tube limiters (Fairchild, LA-2A type) and the 1176 from the late 1960s, 4-8 dB GR; tape
  compression on top.
- **Pitch correction:** none (historical).
- **Effects:** echo chamber, plate; the slapback (one repeat, 80-150 ms, a little darker than the voice) on Sun and
  rockabilly records; doubling and ADT in the British Invasion.
- **What it needs from the voice:** grit and shout from the source (T11), and the chain's saturation separately; strong
  plosives and breaths at close range (85: "breath as part of the rhythm").

#### Contemporary pop and R&B, Latin pop, K-pop, J-pop, C-pop, Eurovision, AC, CCM (81-82, 84, 109-110, 123-126, 130-134)

- **Microphone:** large-diaphragm condenser (U87, C800G, U47 type), cardioid, 10-20 cm, pop filter, in a dead booth
  (RT60 about 0.2-0.3 s). Breathy verses closer (5-10 cm).
- **Editing first:** comping the best phrases of many takes; clip-gain riding word by word to within a few dB; breaths
  lowered 6-12 dB or removed, some kept for intimacy; mouth clicks removed; doubles and harmonies aligned to the lead
  (to within about 5-15 ms, to check).
- **Pitch correction:** Melodyne note by note or Auto-Tune at a moderate retune speed (about 15-50 ms, to check) with
  "humanize" so sustains keep their vibrato. Transparent: centers notes, keeps scoops and the vibrato's shape;
  producers sometimes reduce the vibrato's depth on a last note.
- **EQ:** high-pass 80-120 Hz (steeper on backing stacks, 150-250 Hz); -2 to -4 dB at 200-500 Hz; dynamic notches on
  harsh resonances at 1-4 kHz; +1-3 dB at 3-5 kHz; air shelf +2 to +6 dB from 10-12 kHz, usually after compression.
- **Compression:** serial: an FET (1176 type, 4:1, fast attack, medium release) for 3-7 dB, then an opto (LA-2A type)
  for 3-6 dB; often a parallel bus crushed 10-20 dB and blended under; fader automation over all of it.
- **De-esser:** one or two, 5-9 kHz (lower for men), 3-8 dB on the "s"; a second after the air EQ.
- **Effects:** a short plate or room (0.8-1.5 s, pre-delay 20-60 ms, its return high-passed and low-passed), a tempo
  delay (1/8 or 1/4) mostly on line ends; doubles panned left and right 6-12 dB under the lead in choruses; harmonies
  and ad-libs; subtle saturation.
- **Result:** short-term level of the lead within a few dB over the song (to check on references). Dynamics heard as
  timbre, breath, closeness and the arrangement.
- **What it needs from the voice:** breath and fry at real close-range levels (110: "breath and fry close"); a
  realistic "s"; plosives present (the pop filter and the editor remove most, but the energy below 150 Hz on a close
  "p" is there); a natural top to 20 kHz; S2 and S3 strong, because the level range will be removed; a pitch whose
  sustains are centered after correction (so P1 within a few cents on sustains for this family, M10).

#### Rock and metal (88-108)

- **Microphone:** a dynamic (SM7B, SM57/58 type) at 2-10 cm, or a condenser further back; screams on a dynamic, cleans on
  a condenser (99); cupping for growls (97).
- **EQ:** high-pass 80-120 Hz; cut 300-500 Hz; bite at 1-4 kHz; presence and some air.
- **Compression:** hard: 6-15 dB GR, often an FET with very fast attack and all ratios engaged for aggression (to
  check), plus a leveler.
- **Saturation and distortion:** tape, a distortion plug-in or an amp for edge (103: "lo-fi through a guitar amp").
- **Pitch correction:** light on modern cleans (95, 99, 100's pop punk, 104's 2000s wave); avoided on principle in
  indie and in the first punk wave (100, 103); audible wobble kept as character (103).
- **Effects:** doubled choruses (102, 105), stacks (93, 95), plate or hall 1.5-2.5 s, delay throws on line ends
  (90, 94, 108), gated or digital reverb in the 1980s (101, 107, 108); death metal adds an octave-down layer (97).
- **What it needs from the voice:** grit and screams as source, at levels where 10-15 dB of compression does not turn
  them into noise; the clean-to-scream switch (99); breaths that survive heavy compression (they come up 6-10 dB
  relative).

#### Rap, melodic rap, trap, grime and drill (118-122)

- **Microphone:** a large-diaphragm condenser at 5-15 cm in a booth; live a handheld dynamic, often "eaten" or cupped.
- **Compression:** heavy, 8-12 dB GR in series; de-essing; bright presence.
- **Pitch correction:** none on rap verses; on sung hooks and melodic flows Auto-Tune, often heard while recording
  (119), at a fast retune (0-20 ms), the key set to the beat, humanize low. The effect is the style (119, 120, 121).
- **Effects:** mostly dry and loud (118, 121); doubles on punchlines; ad-libs panned, pitch-shifted (an octave up or
  down), filtered; delays and reverbs on hooks.
- **What it needs from the voice:** crisp plosives and sibilants that read at close range; for the tuned styles a voice
  that slides and cracks so the tuner can turn it into steps and warbles (119: "the break when a note falls outside the
  scale"); breaths untouched by the tuner (they stay natural between the robotic notes).

#### Electropop, EDM topline, hyperpop, synth-pop (107, 112, 113)

- **Pitch:** hard tune (retune 0 ms), formant shifting (+-3 to 6 semitones), pitch shifting up several semitones
  (hyperpop), vocoders (107), vocal chops (syllables cut and pitched as an instrument).
- **Dynamics:** heavy compression, multiband "upward and downward" compression on the whole vocal (to check the
  customary tools), sidechain ducking to the kick (3-8 dB, the pumping, 112).
- **Effects:** long reverbs and ping-pong delays on the drop, clipping and distortion (113), glitch edits.
- **What it needs from the voice:** clean, well-defined onsets (112: "so that pitch correction and chopping track them");
  a voice that tracks without octave errors (M11); the processing is the style.

#### Musical theater (136-141)

- **Microphone live:** a miniature omni at the hairline or on an ear boom (about 10-15 cm from the mouth, above it),
  fixed distance; the operator rides every line. Legit (136) aims at "unmiked-sounding": light compression, a gentle
  3-5 kHz lift for diction, short system reverb. Belt (137): firm compression, de-essing. Pop/rock musical (138): a
  handheld as a prop, mixed like rock.
- **Cast albums:** studio microphones, the orchestra in the room or overdubbed; light correction is likely on modern
  albums (to check).
- **What it needs from the voice:** directivity matters most here: a hairline omni sees the voice from above the
  mouth, darker and with less "s" than on axis (to check direction and size), and the turning of the head changes it
  little because the microphone moves with the head. Older theater (139-141) was unmiked or on foot mics: projected,
  diction first.

#### Folk, singer-songwriter, country (88, 147-153 for context)

- **Microphone:** a condenser at 15-30 cm (or a dynamic live), often the guitar in the same room.
- **Compression:** light to moderate (2-6 dB); modern Nashville at pop levels with correction; Americana and folk
  revivals less processed, correction often avoided.
- **Effects:** short plate or room; doubled choruses in country pop.
- **What it needs from the voice:** a plain, speech-like tone (88), every word intelligible dry, breaths kept "as
  honesty" (88).

#### A cappella: barbershop, vocal jazz ensembles, a cappella pop (75, 78, 142, 143)

- **Acoustic** (barbershop contests, 142): a pair at a distance, no compression, no correction (the just "ring" must
  survive); the group's own balance.
- **A cappella pop** (143): every singer close-miked, the bass octaved and sub-boosted, the beatbox gated and EQ'd as a
  kit, background parts compressed into a pad, the lead on top, heavy correction and editing on records.
- **What it needs from the voice:** for barbershop, just tuning untouched; for a cappella pop, proximity and plosives as
  instruments (the beatboxer's cupped kick).

#### Reggae, dancehall, dub (115-117)

- Dynamic or condenser close; spring reverb and tape echo (Echoplex, Space Echo); the dub mix throws the voice in and
  out of a long echo; modern dancehall adds hard Auto-Tune (116).
- **What it needs from the voice:** clean phrase ends and consonants that make good echo tails.

#### Telephone, lo-fi and distortion as effects (across styles)

- Band-pass about 300 Hz-3.4 kHz (or 500 Hz-3 kHz for a stronger effect), often with distortion: an intro, a bridge, a
  verse in rock, indie, hip hop and bedroom pop. A guitar amp or a cheap microphone (103, 111). The documents mention
  lo-fi (98, 111, 114) but not the telephone voice by name. These are chain presets, never the voice.

### Requirement candidates

Numbered M1 onward (M for the microphone and the mix). Each: the requirement, why, a check.

- **M1 S1 measured at the source.** The dynamics range (S1) is measured on the voice before any compressor or fader, as
  on-axis SPL at 1 m (or a stated distance) in a free field, and also as radiated power.
  Why: the present 11 dB may include the 2:1 compressor; on-axis and power ranges differ by the beam.
  Check: render the mark ladder with PJ_SINGER_COMP=1 and with the default; report both; S1's target applies to the
  first. A pre-compressor dump (like PJ_SINGER_DUMP, taken earlier in render()).

- **M2 The compressor by style family.** The singer's level hold is a property of the style: none for the classical and
  acoustic a cappella styles (and never in front of the hall's path); light (2:1, 2-5 dB GR) for jazz and folk; serial
  (fast peak, slow leveler, 6-12 dB GR in all) with clip-gain leveling before it for pop, R&B, rock, rap.
  Why: one 2:1 hold for a Lied and a pop song is wrong for both.
  Check: per family, the gain reduction's median and 95th percentile over a reference song fall in the family's range;
  for the classical family the hall's input equals the uncompressed voice (bit-exact with the hold off).

- **M3 A microphone model on the singer.** Pattern (omni, cardioid, figure-8, and in between), distance (2 cm to 3 m),
  angle, and the proximity effect that follows from them; the near-field level (about 1/r, with the mouth's size
  limiting it under about 3 cm).
  Why: the styles differ along distance more than along any other engineering axis; "the microphone played" (Y13, Y16)
  needs a microphone.
  Check: the proximity boost of a first-order pattern against a point source: gain over the far field
  = |1 + B / (j k r)| with B the gradient share (cardioid 0.5, figure-8 1). A cardioid at 5 cm gives about +15 dB at
  100 Hz (k r = 0.092, sqrt(1 + (0.5 / 0.092)^2) = 5.5), at 30 cm about +2.6 dB; a figure-8 at 5 cm about +21 dB. The
  rendered low-end rise matches within 1 dB.

- **M4 Mic technique as the singer's control.** In the close-miked styles the singer moves: closer for whispers and
  intimacy, back on belts and loud high notes (roughly double the distance or more, -6 dB at the microphone and less
  proximity bass), turned slightly off axis on hard plosives. Planned with the phrase (the director's line), not per
  note.
  Why: the documents name it in 22 of the 85 styles reviewed; it compresses the range acoustically and changes the
  color; it is the crooner's and the cabaret singer's craft.
  Check: in a pop or jazz ballad render, the distance follows the level (correlation of log distance with the source
  level > 0.6, to check); at the microphone the ppp-fff range is smaller than at 1 m by the distance change.

- **M5 Sibilants with a real spectrum and level.** "s", "sh", "f", "th", "z" with their bands (an "s" peaking around
  4-6 kHz in men and 6-9 kHz in women, to check), their beam (more forward than vowels), and a level such that above
  5 kHz the "s" exceeds the vowels around it by a realistic margin while its broadband level stays under them (W3).
  Why: de-essing, air EQ and presence EQ are tuned for real sibilants; a synthesized voice with weak or narrow ones
  breaks every pop chain.
  Check: on a spoken-and-sung reference text with many sibilants, the 5-10 kHz band energy of each "s" against the
  following vowel within +-3 dB of a real singer's recording of the same text (the owner's or a licensed dry stem; to
  pick).

- **M6 Plosives as air.** The lip release of p, b, t (and the puffs of aspirated stops) is given as the mouth's flow,
  not only as radiated sound. A microphone within about 15 cm and near the axis receives it as a low-frequency thump;
  a pop filter, an angle of 20-30 degrees or a larger distance removes most of it.
  Why: close-miked styles are recorded through or around plosives; their absence or a pasted-on pop is audible.
  Check: a "p" sung into a cardioid at 5 cm on axis shows a burst under 150 Hz at least 10 dB over the following
  vowel's energy in that band (to check against a real recording); at 30 cm, or 30 degrees off axis, or with the
  filter flag, at least 15 dB less.

- **M7 Dynamics that survive the chain.** For each style family, the dynamic marks remain distinct after that family's
  reference chain and level matching: through the source spectrum (the alpha ratio, 1-5 kHz against 50 Hz-1 kHz;
  H1-H2; the 2-4 kHz band), breathiness and vibrato extent.
  Why: in a mixed pop song the level difference between pp and ff is mostly gone; what remains is S2 and S3.
  Check: the mark ladder through the pop chain, loudness-matched: the alpha ratio rises monotonically from ppp to fff
  by at least about 10 dB in all (to set from real voices, to check); an ABX test of pp against ff, loudness-matched,
  at least 90 % correct for the owner. A wide vibrato through the chain shows no pumping at the vibrato rate (level
  modulation under 1 dB).

- **M8 The voice's directivity, and the singer turning.** The lead singer radiates with a frequency-dependent beam
  (near omni under 500 Hz, forward above 2 kHz, most forward for sibilants) that depends a little on the mouth's
  opening, and turns phrase by phrase as the synth leads and the choir already do (Performer::projectOn).
  Why: the room, the hall's mains, a hairline microphone and a close microphone each hear the voice differently;
  turning is part of a live singer's sound.
  Check: rendered horizontal patterns at 0, 45, 90, 135, 180 degrees in octave bands against a published singing
  directivity set (to pick and check); deviations within 2 dB to 4 kHz, 3 dB above.

- **M9 Breaths at real levels, kept apart.** Breath intakes have a real spectrum (mouth: broad, open; nose: narrower,
  with nasal resonances) and length (about 0.15-0.6 s by the time free), and a level relative to the vowels that is
  right at the microphone's distance. They are rendered (or tagged) as their own channel so the style's chain can
  keep, lower or remove them as an editor does.
  Why: compression lifts them by the voice's gain reduction; their treatment is the editor's choice per style
  (SingingBreathing 82, 107, 109, 110, 123, 124, 131); the present breath level is tuned for one compressor setting.
  Check: through the pop chain with "breaths kept", the intakes sit about 10-20 dB under the phrase (to check on
  reference stems); with "breaths lowered", 6-12 dB less; the breath channel is silent outside breaths.

- **M10 Three ways of being in tune.** The singer's pitch has three named settings by style:
  - **natural** (classical, jazz, folk, punk, indie, barbershop): the human contour, P1-P3 as written;
  - **transparently corrected** (contemporary pop, R&B, AC, CCM, Latin, K/J/C-pop, Eurovision, modern country and
    cast albums): the sustained part of each note centered on the intended pitch, the drift in it reduced, the
    vibrato, scoops, falls and transitions kept;
  - **hard-tuned** (melodic rap, trap, modern dancehall, EDM topline, hyperpop): the pitch held flat within a note,
    steps between scale notes, the vibrato removed or turned into steps, the tuner's artifacts.
  Why: correction is a style marker in about 12 of styles 59-143 and expected-but-invisible in about 14 more; a
  listener of those styles hears an uncorrected sustain as sour.
  Check: on sustained notes (over 300 ms, excluding the first and last 80 ms): natural, mean deviation and drift as
  measured in uncorrected recordings of the style (to measure); transparent, the mean within +-5 cents of the target
  and the vibrato's extent within 10 % of the natural rendering; hard, the within-note pitch within +-2 cents and
  transitions under 20 ms.

- **M11 Trackable by a real tuner.** Every voiced frame of the rendered voice is tracked by a standard pitch tracker
  without octave or gross errors, except where creak, fry, grit or a deliberate break is asked for.
  Why: so that a real Melodyne or Auto-Tune can be run on a dry stem as a comparison, and so a built-in tuner stage
  (M12) behaves like a real one.
  Check: pYIN (or YIN) on the dry render against the singer's own f0 log: gross error rate (more than 50 cents off)
  under 1 % of voiced frames on clean singing.

- **M12 Correction toward the intended tuning.** A transparent correction aims at the pitch the singer intends (just
  against the chord, P8; the maqam's tuning; a blue note's bend), never at the 12-tone grid. A hard tune aims at a
  scale from the piece (key, chords, maqam), chromatic where the piece's blue notes need it.
  Why: the grid destroys P8 and the barbershop ring (142); a wrong scale makes the hard tune snap to wrong notes.
  Check: with transparent correction on, a held major third against a sustained chord stays 12-16 cents under equal
  temperament; with hard tune, every step lands on a note of the piece's scale.

- **M13 A dry mono stem.** The singer can be rendered alone, before any chain, at 48 kHz, one channel, 32-bit float
  WAV, with its tag file (phoneme, syllable, note, breath, voiced or not, intended pitch in cents, mark), so the owner
  or an engineer can run real plug-ins on it.
  Why: the ear decides (goal 4); a real chain on the synthetic voice is the strongest test of M5-M12.
  Check: the stem plus a zero chain reproduces the singer's output (difference under -120 dB with the hold off).

- **M14 Doubles and stacks as performances.** A doubled lead and stacked harmonies are new performances of the same
  singer (own stream in src/streams.h): independent micro-timing (edited to within about 5-15 ms of the lead), own
  small pitch deviations (a few cents), the double's consonant ends and breaths thinned as an editor would. ADT (a
  copy delayed 20-40 ms and modulated, to check) is a separate effect.
  Why: the doubled chorus is a defining sound of the pop and rock families; a copy sounds like a chorus pedal.
  Check: the onset differences between lead and double over a chorus: median 5-15 ms, no fixed offset; the
  correlation of their pitch deviations below 0.5.

- **M15 Grit in the source, saturation in the chain.** Fry, creak, false-fold grit and screams come from the folds (T10,
  T11) and appear only where the style or the director asks; tape, console, microphone and amp saturation are chain
  stages by style.
  Why: Chicago blues, punk and rock combine both; mixing them up makes one unusable.
  Check: the source's grit shows as aperiodicity and subharmonics in the glottal signal; the chain's saturation shows
  as level-dependent harmonic distortion of the whole signal; each can be switched off alone.

- **M16 A clean, natural top.** Breath noise and harmonics to 16-20 kHz at a real voice's levels; no aliasing,
  modulation noise or tones above 10 kHz; silence is silence.
  Why: the air shelf (+2 to +6 dB) and 10-15 dB of compression expose everything up there.
  Check: on a sustained [a] at mf, non-harmonic components above 10 kHz at least 60 dB under the harmonics nearby
  (except breath noise, which follows the source's aspiration level); the spectrum's slope above 5 kHz within a
  real voice's range (to measure on dry stems); through the pop chain no audible fizz (the owner's ear).

- **M17 The lead in front, measurably.** In the band styles the lead singer's direct-to-reverberant ratio, its
  pre-delay and its level over the band in the 1-4 kHz band are set per family and measured.
  Why: Y4 ("in front, never covered, never sticking out") is not measured; the singer's larger room (approved) must
  not push the voice back.
  Check: the direct-to-reverberant ratio at the listener for the lead (pop: the voice clearly dry-dominant, about
  +6 to +15 dB, to check against references); the lead's short-term loudness in 1-4 kHz against the band's, per
  section, within a family range set from reference mixes (to measure).

- **M18 Chain presets as named styles, not voice settings.** Telephone, lo-fi, amp, Leslie, slapback, ADT, vocoder,
  hard tune, formant shift, chops and sidechain pumping are presets of the singer's chain chosen by the style or the
  director; none of them changes the singer's performance except where a style's singer performs for the effect
  (M19).
  Why: keeps the voice physical (goal 3) and the effects honest.
  Check: each preset can be turned off and the singer's dry stem is unchanged.

- **M19 Singing for the tuner.** In the hard-tuned styles the singer performs as such singers do: notes aimed at the
  scale, slides through to make the tuner step, deliberate strain into cracks (119, 120), little vibrato; in the
  transparent styles the singer sings naturally and the correction does the rest.
  Why: the artists hear the tuned voice while recording and play it as an instrument (119); a classical contour put
  through a hard tune sounds like a mistake, not the style.
  Check: by ear, against the references below; measurably, the slides' rate and the share of time near scale notes
  in the raw contour compared with isolated raw vocals of the style, if any can be found (to check).

- **M20 Mouth noise as a closeness cue (optional).** Small lip and tongue clicks at onsets after a silence, at low
  level, only in the very close styles (bedroom pop, bossa nova, ASMR-like intimacy), off by default.
  Why: at 2-5 cm they are part of the "closeness as authenticity" (111); everywhere else editors remove them.
  Check: present only when asked, at least 25 dB under the following vowel (to check).

#### Pitch correction in detail (for M10-M12 and M19)

How the two tools behave, as far as an engineer sees them (the exact algorithms are proprietary; this is behavior,
to check against the tools' manuals):

- **Auto-Tune (Antares), automatic mode.** It detects the pitch, finds the nearest note of the set scale, and moves the
  pitch toward it with a time constant, the retune speed (0 ms: instant; tens of ms: natural; 100-400 ms: very
  gentle). "Humanize" slows the retune on sustained notes so a held note keeps its vibrato while short notes snap.
  "Flex-Tune" corrects only when the singer is already near the target, leaving transitions, scoops and expressive
  bends alone. A natural-vibrato control scales the vibrato. Formant correction keeps the vowel's formants when the
  pitch moves. Unvoiced sound passes through.
- **Melodyne.** It analyzes the take into note "blobs", each with a pitch center, a drift (the slow movement within the
  note) and a modulation (the vibrato). Correction moves the center toward the target by a percentage and reduces the
  drift by another; the modulation is scaled separately; note transitions and their timing are edited by hand.
  Formants move with or without the pitch as chosen.
- **On vibrato.** A 5-6 Hz vibrato has a period of 170-200 ms. At retune speeds well under that, an automatic tuner
  flattens it; at speeds near it, it narrows and distorts it (the peaks pulled more than the zero crossings, a
  slightly square shape); with humanize, long notes keep it. If the extent approaches half the distance to the next
  scale note (about +-50 cents to a semitone neighbor, more to a whole-tone neighbor), a fast tuner flips between the
  two notes: the "warble" (112, 113, 119). Melodyne keeps the vibrato's shape and moves its center; its depth is
  reduced only when asked.
- **On scoops.** A scoop from below (jazz, pop, enka's and J-pop's shakuri) is a transition into the note. A fast
  automatic tuner shortens it into a step, often with a hiccup where the tuner jumps from the lower scale note to the
  target; a slow one, or Flex-Tune, leaves most of it; Melodyne leaves it unless the drift correction is high or the
  transition is edited.
- **On falls.** A fall-off at a phrase's end sweeps out of the note; a hard tune walks it down the scale in steps (a
  staircase); a transparent correction leaves it, or the editor cuts it shorter.
- **On breaks.** A register flip, a crack or a yodel's jump confuses the pitch detector for a few periods: a glitch,
  sometimes an octave error, in the corrected voice. Hard tune exaggerates cracks (119, 120 prize this). Fry and
  rough voice give octave errors (the detector locks onto a subharmonic or loses the period).
- **On noise.** Breathy voice tracks weakly; at low periodicity the tuner either passes the sound unprocessed (a sudden
  natural fragment between tuned ones) or shifts the noise with the voice, which gives a phasey, metallic edge.
  Unvoiced consonants and breaths pass through untouched (113, 119).
- **The hard-tune signature,** what the singer must reproduce to imitate it: a piecewise constant pitch within each
  note; transitions of a few ms to about 20 ms; no jitter or drift left within a note (the voice sounds unnaturally
  periodic, "robotic"); the warble on wide vibratos and long slides; the formants unchanged (when formant correction
  is on), so the vowels stay natural while the pitch steps; artifacts at the transitions (a short smear as the shift
  ratio jumps).
- **Imitation, two routes:**
  - **In the control** (the folds told the corrected pitch): artifact-free and physically consistent. Right for the
    transparent styles, whose ideal is no audible trace, and the cheaper route.
  - **On the audio** (a pitch-shifting stage after the singer, a tuner with retune speed, humanize, scale, formant
    keeping): reproduces the artifacts that carry the hard-tune styles. Right for those styles.
  - Both measured against the same statistics (M10). The dry stem (M13) lets the owner compare with a real tuner.
- **Where correction is a style marker and where it is invisible** (styles 59-143):
  - **marker, hard tune:** 112, 113, 116 (modern dancehall), 119, 120, 121 (Chicago drill), parts of 131;
  - **invisible but expected:** 82, 95 (modern), 99 (cleans), 100 (pop punk), 104 (2000s), 107 (revivals), 109, 110,
    111 (mild), 124, 125, 126, 130, 132, 133, 137-138 (cast albums, to check), 143 (records);
  - **absent, sometimes on principle:** 59-81, 83-94 (historical), 96-98, 100 (first wave), 101-103, 105-106 mostly,
    122, 127-129, 134, 136 (live), 139-142.

#### What compression does to the dynamics a singer must produce

- **Classical in a hall:** nothing is compressed; the listener hears S1's full range. The 37 dB target stands, and the
  hall's own noise and the orchestra set its practical floor.
- **Jazz:** 2-5 dB of compression on a close microphone, plus the singer's own leaning in: the soft end comes up (the
  close microphone and the proximity make a whisper full, 69), the loud end is reduced by backing off. The mix keeps
  perhaps 15-25 dB (to check). S1 matters, S3 (the character of the soft voice) more.
- **Pop, R&B, rock, rap:** editing, compression and automation leave a few dB. The pp and ff the score asks for are
  heard as color and closeness: S2's slope (dB of 2-4 kHz per dB of level) and S3 (breathy, close pp; pressed, bright,
  twangy ff) are what remain. The singer must still sing the full range at the source, because the timbre comes from
  doing it, and because a real voice at pp has a lower signal-to-breath ratio, which the compressor reveals as
  breathiness. A voice that makes its pp by turning the level down without changing the source would sound, after
  compression, like an ff played quietly: the "machine" verdict.
- **Consequence for the requirements:** S1 is a source requirement for all styles; M7 (the marks distinct after the
  chain) is the requirement the band styles are heard by. The practice (PracticingSinging.md 4) should measure both.
- **Consequence for the breaths and consonants:** every dB of the voice's gain reduction is a dB the breaths, the
  room and the consonant tails gain relative to the vowels. Their levels must be right before the chain (M5, M6, M9),
  not tuned by ear through one compressor setting.

### Test material

Each reference is a commercial or historical recording the owner can find; listen for the named point. Years and
details I am not sure of are marked.

- **Proximity and the crooner's straight core:** Frank Sinatra, "In the Wee Small Hours of the Morning" (1955): the
  close, warm low end; vibrato only at the tails. Chet Baker, "My Funny Valentine" from "Chet Baker Sings" (1954): a
  near-whisper that sounds full. Astrud Gilberto with Stan Getz and João Gilberto, "The Girl from Ipanema" (1964):
  straight, airy, close, breath under the tone.
- **Breath kept as intimacy, and closeness:** Billie Eilish, "when the party's over" (2018, to check the year): the
  breaths and mouth detail at very close range under modern processing. Elliott Smith, "Between the Bars" (1997): a
  doubled whisper.
- **Perceived dynamics under compression:** Whitney Houston, "I Will Always Love You" (1992): the unaccompanied opening
  against the final chorus; measure the short-term loudness difference and compare it with how large the difference
  sounds. Nirvana, "Smells Like Teen Spirit" (1991): the quiet verse and loud chorus heard in the voice itself (102).
- **Slapback:** Elvis Presley's Sun singles, e.g. "Mystery Train" (1955): one repeat on every attack.
- **Double tracking and ADT:** The Beatles, "Tomorrow Never Knows" (1966): the voice through a Leslie; Ozzy Osbourne,
  "Crazy Train" (1980): the doubled, straight lead (94).
- **Distortion and lo-fi as effects:** Beastie Boys, "Sabotage" (1994): the distorted vocal; The Strokes, "Last Nite"
  (2001): a band-limited, lo-fi vocal (to check how it was made).
- **Hard tune as the style:** Cher, "Believe" (1998): the first famous steps, on a few phrases only. T-Pain, "Buy U a
  Drank" (2007), and Kanye West, "808s & Heartbreak" (2008): the whole vocal tuned, the warble. Future's tuned hooks
  (to pick a track): strain and cracks through the tuner (119, 120). 100 gecs, "money machine" (2019): hyperpop's
  pitch and formant shifts (113).
- **Transparent correction:** a current mainstream pop ballad, against the same singer's unedited live take where
  available: listen for how centered the sustains are and how the vibrato's center stays still.
- **Musical theater:** "Defying Gravity" from the Wicked cast recording (2003): the belt, compressed and bright (137);
  an early Rodgers and Hammerstein original cast album (Oklahoma!, 1943): unamplified legit diction (136, 139).
- **Just intonation uncorrected:** a barbershop quartet contest recording (142): the ring that a 12-tone corrector
  would remove.
- **Synthetic precision as the aesthetic:** a Hatsune Miku track (135): what "no breath unless drawn" sounds like; the
  opposite of what pajupilli's singer should be in every other style.

Synthetic test renders (to build with the singer, all 48 kHz, mono dry stems plus the chain's stereo output):
- the mark ladder (pppp-ffff on [a], A3 and A4), dry and through each family's chain, loudness-matched (M1, M2, M7);
- a word list rich in p, b, t, s, sh, f at 3, 5, 10, 15, 30 and 100 cm, on axis and at 30 degrees, cardioid and omni
  (M3, M5, M6);
- the singer turning 0-180 degrees on a sustained [a] and on "sss" (M8);
- a phrase with breaths, through the pop chain with the breaths kept, lowered and removed (M9);
- a held note with a +-60 cent vibrato, a scoop from a minor third under, a fall at the end, and a register flip,
  through transparent and hard tuning at retune speeds 0, 20, 50 and 100 ms (M10-M12, M19);
- a doubled chorus against a copied-and-delayed one (M14);
- a sustained [a] at mf through a +6 dB shelf at 10 kHz and 12 dB of compression, for the top's cleanliness (M16).

Listening files for the owner follow the standing rules (each pair names the instrument, the change and the seconds;
plain mpv command lines with absolute paths).

