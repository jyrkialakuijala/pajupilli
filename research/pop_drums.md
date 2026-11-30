# Pop drums: tuning, damping, and how the snare is processed and replaced

Research for `PopDrums.md` (the plan), 2026-11-29. Asked by the owner: "let's do a bit of research on
tuning pop drums" and "let's do research on snare replacements -- or how snare is processed".

Marks: **[web: tag]** from a page read today (section 9); **[memory]** from general knowledge, not
checked; **[model]** read from this project's code; **[calc]** worked out here. The pages are
makers' guides, studio magazines and tutorials, not measurements of records. Two pages could not be
read (refused): one on a dry 1970s kit, one on using samples.

## 1. Short answer

- **Pop tuning is low to middle, and short.** The pitch matters less than the decay. A record's
  drums are made short by three means together: the two heads tuned apart, weight on the batter,
  and a gate or editing afterwards.
- **The numbers a tuning guide gives** [web: TG]: a 22" bass drum's note at D#1 to E1 (39 to 41 Hz);
  a 14" snare's note E3 to A#3 (165 to 233 Hz), its lower head a fifth above the upper in lug pitch
  and never over 400 Hz; toms a third or a fourth apart, a 10", 12", 16" set at C3, G2, D2.
- **For recording, the resonant head higher** than the batter: "a more controlled sound... a good
  choice for recording" [web: TG]. Equal heads ring longest. This is the main tuning lever for the
  pop set's toms.
- **Weight on the head lowers and shortens it.** A cloth, a wallet or a heavy overlay "drops the
  pitch, reduces overtones, and makes the drum sound darker, shorter" [web: A5]. That is the fat,
  dry snare of the 1970s and of today's pop.
- **The snare on a pop record is rarely one drum heard once.** It is the close microphones, shaped
  (gate, equaliser, compressor), plus its share of the overheads and room, plus very often one or
  more samples blended in or put in its place, plus added reverberation. Replacing began in the
  late 1970s and is routine now [web: DR, SR].
- **What this means here:** our snare is a model, so nothing leaks into it and every stroke can be
  made as even as we like. The reasons for replacing mostly do not apply. What does apply is the
  *sound* replacing produces: even, full, short, with a chosen tail. Section 8 says how.

## 2. Tuning, drum by drum

### 2.1 Bass drum

A guide's table [web: TG] (the note is the drum's; lug pitches are the head tapped at a lug):

| Size | The drum's note | Batter lug | Resonant lug |
|---|---|---|---|
| 24" | C1 to D1 (33 to 37 Hz) | 49 to 55 Hz | 74 to 82 Hz |
| 22" | D1 to E1 (37 to 41 Hz) | 55 to 61 Hz | 82 to 91 Hz |
| 20" | F1 to F#1 (44 to 46 Hz) | 64 to 68 Hz | 96 to 101 Hz |
| 18" | G1 (49 Hz) | 71 Hz | 107 Hz |

(The page prints the note and the two lug pitches; the hertz of the note is worked out here from
batter lug ÷ 1.5 [calc].)

- The resonant head a fifth above the batter in lug pitch, though "some people prefer the opposite
  while others prefer the heads closer" [web: TG].
- Engineers disagree on the batter: one tunes it until the wrinkles are gone and then half a turn
  more for bounce, with the front head "quite high too" for punch [web: EG]; another found a tight
  batter "tubby" and went down to finger-tight for a lower note [web: SS].
- The port: "small and off-centre" [web: EG]; about 6" [web: WT]; a hole "creates a drier, punchier
  sound with a more defined attack" [web: WT]. With the front head off: "the more old-school rock
  sound" [web: SS].
- Inside: a small rolled towel touching both heads, not a duvet [web: EG]; how much of a pillow
  touches the heads sets the muffling [web: WT].
- The click: a plastic beater side, or a plastic card taped just off the head for a slap [web: SS].

**Against the model** [model]: the `studio-kick` is 22" x 16" at 48 Hz (G1), ported, a pillow, a
hard beater, 0.11 s. That is a minor third above the guide's 22" (39 to 41 Hz) and where the guide
puts an 18". The kit plan moves it by up to two semitones for the piece's harmony. Worth trying:
E1 (41 Hz) as the pop set's kick, by ear against the bass guitar.

### 2.2 Snare

- **The drum's note:** "most 14" snare drums sound good with a fundamental pitch in the range of"
  E3 to A#3, 165 to 233 Hz [web: TG].
- **The two heads** (lug pitches) [web: TG]:

| The drum's note | Interval | Batter lug | Snare-side lug |
|---|---|---|---|
| E3 | fifth | 229 Hz | 343 Hz |
| F3 | fifth | 240 Hz | 359 Hz |
| F#3 | fifth | 252 Hz | 378 Hz |
| G3 | fifth | 266 Hz | 398 Hz |
| G#3 | fourth | 299 Hz | 398 Hz |
| A3 | major third | 318 Hz | 400 Hz |
| A#3 | none | 356 Hz | 400 Hz |

- The snare-side head is 3 mil thin and is kept under a lug pitch of 400 Hz [web: TG, WT]. A higher
  snare-side head "helps minimize snare buzz"; a lower batter "avoids choking the drum" [web: TG].
- Another source's ranges: batter 220 to 349 Hz (A3 to F4), snare-side 330 to 391 Hz (E4 to G4),
  most often a fifth apart [web: WT].
- Wires: too tight chokes the drum [web: EG].
- **By style** [web: A5]: funk and hip hop "dry, fat, and short"; rock "controlled but still
  punchy"; jazz "a little more open and ringy"; R&B and neo-soul "very dampened, low, and thick".
  Pop is named with funk and hip hop as wanting a dry crack.
- **For the reference sound** (section 6a of the plan: fat, fairly low, short) this points to the
  low end of the table, E3 to F#3, with weight on the head [calc from the above].

**Against the model** [model]: the studio kit sets the batter to Bb3 (233 Hz) and the snare head
to E4 (330 Hz), a tritone apart, moved with the kit for the harmony. Whether those are the heads'
own lowest modes or lug pitches decides how they compare with the table (a lug pitch is about 1.6
times a head's own lowest mode). If they are the heads' own modes, the lugs are near 371 and 525
Hz: a high snare, its lower head above what a real one bears. **To do before step 3 of the plan:**
measure the drum's note and both lug pitches on the model, and state them in the table's terms.

### 2.3 Toms

- **The drum's note by set** [web: TG]. The rows that matter for a pop set:

| Set | Interval | 10" | 12" | 14" | 16" |
|---|---|---|---|---|---|
| 10, 12, 16 | fourths | C3 131 Hz | G2 98 Hz | | D2 73 Hz |
| 10, 12, 14, 16 | "call to post" | D3 147 Hz | B2 124 Hz | G2 98 Hz | D2 73 Hz |
| 10, 12, 14, 16 | fourths | E3 165 Hz | B2 124 Hz | F#2 92 Hz | C#2 69 Hz |

  (The page's table came through with its columns uncertain; these rows are the ones that are
  consistent with its worked four-tom example. To be read again before use.)
- "A pitch separation of 'thirds' is the most common setup" [web: EG]. Few toms: larger intervals;
  many: smaller [web: TG]. The notes can move a few semitones together [web: TG].
- **How long it rings is the two heads' relation** [web: TG] (lug pitch as a multiple of the
  drum's note):

| Resonance | Batter | Resonant | |
|---|---|---|---|
| maximum | 1.75 | 1.75 | slowest decay; live |
| high | 1.5 | 1.85 | |
| medium | 1.4 | 2.0 | |
| low | 1.2 | 2.3 | "a more controlled sound... a good choice for recording" |

  With the batter the higher one: more attack [web: TG]. Raising only the resonant head two turns:
  "a more choked sound, with an after-ring"; lowering it far under the batter: a "doink" [web: EG].
- **Damping:** as little as possible; tissue taped at the edge of the resonant head, or both
  heads on a floor tom, "took off the excessive ring without killing the sound" [web: SS, EG].
- The falling pitch of a struck tom was not discussed on any page read. Our tom model has it from
  the heads' stretching [model].
- Single-headed (concert) toms of the 1970s: on no page read [memory: section 3.2 of the plan].

**Against the model** [model]: the studio kit's toms are 10" D3, 12" A2, 13" G2, 14" E2, 16" C2,
low 16" A1: inside the guide's ranges, the two 16" at and under its lowest. Both heads are at one
tension (`PJ_TOM_RESO` 1.0): maximum resonance, the live and jazz choice. **For the pop set: the
medium or low row**, the resonant head at 1.4 to 1.9 times the batter's lug pitch, which is about
2 to 3.7 times its tension [calc], then a little edge damping.

### 2.4 Tuning to the song

- Suggested by several: the kick on the key's root or its fifth; toms on root, third and fifth;
  a snare on the fifth with a kick on the root [web: search]. "When a kick hits a bass line, it's
  usually safest to tune it to the key note" [web: search].
- What to avoid: a tom a tritone from the root, a kick a semitone off [web: search].
- Doubted by others: worth the time for a tom-heavy piece, little point otherwise [web: EG]; a
  drum's pitch falls or rises as it sounds, so a tuner misleads [web: search].
- **Here it is built**: `planKit` moves the whole kit a semitone or two to sit in the piece's
  harmony [model]. The sources support that more for the kick and toms than for the snare.

## 3. Damping: what each means does

| Means | Effect | Source |
|---|---|---|
| In general | weight on the head takes away the fast vibrations, so the overtones; the lows stand out: "a subjectively fatter sound" | A1 |
| Small pads at the edge | "reduce annoying overtones, while the 'body' of the sound remains intact" | A1 |
| A gel pad | nearer the centre: more damping; near the rim: more open; a bigger piece: more | A5, WT |
| A ring laid on the head | "reduce overtones and focus the drum's sound"; stacked for more | A5, WT |
| A heavy overlay (a second, weighted skin) | "drops the pitch, reduces overtones, ... darker, shorter, and more controlled"; "thuddy, '70s-style snare sounds"; the thick film makes the transient more aggressive | A5, A1 |
| A wallet | "heavy enough to lower pitch & kill ring" | A5 |
| A tea towel or tablecloth over the head | "vibe-y, thuddy tones"; "an extremely short, dry, and compressed snare sound" | A5, A1 |
| Tape | reduces ring; several strips, more | A5, WT |
| An internal pad against the batter | reduces overtones and ring | A5 |
| Detuning the lower head from the upper, or the batter a quarter to half a turn down | "a slightly more dry, funkier sound" | WT |
| Fewer plies | single-ply: longer, brighter; two-ply: warmer | EG |

- The dry, heavily muted sound is a present fashion as well as a 1970s one [web: A1].
- One engineer's caution: "by damping the sound, you'll tend to reduce the quality of tone";
  tune first, damp last [web: EG].

**For the model:** damping is an added mass and an added loss on part of the batter, at the edge
(overtones only) or over the whole head (pitch down, everything shorter). A membrane model can do
both honestly. The brushes already rest on a moving head in `research/toms.md` 4.3; the same
mechanism serves.

## 4. How the snare is recorded and shaped

- **Two microphones on the drum:** the top one gives the stick's crack and the body, the bottom
  one the wires. The bottom one's polarity is turned over so the two add: a "fuller snare sound"
  [web: IZ]. The overheads and the room microphones carry the rest of the drum.
- **A gate or expander** removes what leaks in between strokes; pop "prefers isolation"
  [web: IZ]. A start for the release: about 200 ms [web: search].
- **The equaliser's zones.** Sources differ; the ranges as given:

| Zone | Where | Source |
|---|---|---|
| The body ("the meat") | 100 to 250 Hz; 150 to 250 Hz; often near 200 Hz | IZ, search |
| Mud | 250 to 500 Hz | search |
| Ring | 400 to 800 Hz; a narrow cut somewhere in 500 Hz to 1.5 kHz | search |
| The crack | 800 Hz to 1.5 kHz; or 2 to 4 kHz; or about 5 kHz | IZ, search |
| Air, the wires' sizzle | 8 kHz and above (the bottom microphone may already give it) | IZ, search |

- **Compression:** a slow attack, so the first few milliseconds pass and the crack is kept
  [web: search]. No source read today gave ratios or times in numbers.
- **Parallel compression:** a heavily compressed copy mixed under the plain one. A variant: gate
  the copy to take its sustain away and make it bright, as an attack layer [web: search].
- **Transient shaping:** more attack for "thwack", more sustain for "room and body" [web: IZ].
- **Saturation** on a parallel path [web: IZ].
- **Reverberation:** for pop "a brighter plate", then more air on its return [web: search]. Heavy
  gating thins the drum, and reverberation gives the body back [web: search]. The 1980s: gated;
  the 1990s: large and wet [web: IZ].
- The usual settings in numbers (ratio 3 to 6, attack 10 to 30 ms, plate 1 to 2 s with a short
  pre-delay) are common knowledge among engineers but were on no page read today [memory].

## 5. Replacing and reinforcing the snare with samples

**History.**

- Begun by Roger Nichols with Steely Dan in the late 1970s (1978 by one account), with a machine
  built for it during the "Gaucho" sessions [web: DR, search].
- In the 1980s drummers' strokes fired samples through hardware; from about 2000 software does it
  inside the recording program. The pages read name the software of 2006 to 2010 but give no dates
  for the hardware [web: SR; the decades: memory].
- By 2011 "a routine production job in genres ranging from pop and indie to high-tempo metal"
  [web: SR]. Most needed in rock and metal, to cut through the guitars; in indie and soul it must
  be "more natural and less obtrusive" [web: SR].

**How.**

- A stroke is found on the snare's own track (or on a contact pickup's click) by level or by
  transient, and a sample is played at that moment [web: SR].
- The stroke's loudness chooses among several loudness groups (five in one example), each with
  several samples, so that two strokes are not the same recording. Without that: the
  "machine-gunning" of one sample repeated [web: SR].
- Rolls and flams are the hard part: the detection is ridden by hand through them, "there's really
  no substitute here for hard work" [web: SR]. Ghost notes: not covered by any page read.
- The sample and the drum must start together and move the same way, or they cancel [web: SR].

**How much.**

- "From subtle reinforcement to total replacement" [web: SR]. No page gave a usual share.
- Reinforcement: the kit recorded as usual, single strokes of it sampled at several loudnesses at
  the start of the session, and those blended back in [web: SR].
- Replacement: the snare damped while recording so that the overheads hardly hear it [web: SR].
- One mixer's view: samples are for adding ring or room tone; "don't think of them as replacing
  the original snare" [web: IZ].
- **The reverberation trick** (credited to Andy Wallace): the sample is not heard itself; it is
  sent "100 percent wet to a reverb", so the drum's reverberation comes from a clean, even stroke
  with no hi-hat in it [web: SR].

**Why.** Every stroke as solid as the last; clarity; no leakage; a tone the room or the drum did
not give [web: SR, IZ].

**Layers in programmed pop** [web: search]:

- A snare is built of a transient, a body and a tail, often three sounds.
- The body can be a low drum tuned to about 120 to 220 Hz. The crack is a bright layer (2 to 5 kHz
  by one source, 6 to 9 kHz by another). The tail is noise or reverberation.
- A clap or a burst of noise is laid on for texture. A clap has several attacks and reaches its
  body late; for a tight stroke it is started from its second attack. It is kept quieter than the
  snare and given a short, wide tail.
- The layers are cut so that they do not sit in the same range; the lows are left to the body.

Critics hold that a replaced drum is a drum machine by another road [web: DR].

## 6. What was not found

- A breakdown of the drums on the owner's reference records (section 6a of the plan).
- Decay times in seconds for any drum, on any page.
- Compressor settings in numbers; usual blend shares of sample and drum.
- How ghost notes are kept through replacement.
- The single-headed toms and the kick without its front head as a 1970s practice (one page
  mentions the front head off as "old-school rock").

## 7. What it changes in the plan

1. **The pop kick lower:** try E1 (41 Hz) against today's G1.
2. **The pop snare low and weighted:** the drum's note E3 to F#3, the lower head a fifth above in
   lug pitch and under 400 Hz, and a weight on the batter (the plan's "damping ring" becomes a
   choice among edge damping, a ring and a full overlay). First measure where the model's snare is.
3. **The toms' resonant heads higher** than their batters (the guide's medium or low row), in
   place of equal heads.
4. **Three toms a fourth apart** (C3, G2, D2) as the pop set's first tuning; thirds as the option.
5. **The kit's move with the harmony** stays; the sources back it for kick and toms.

## 8. The snare of a record, on a model

Why engineers replace a snare, and what each reason asks of us:

| Their reason | On a model |
|---|---|
| Leakage of the hi-hat and cymbals into the snare's microphone | none: each drum is its own model. Nothing to do |
| Uneven strokes | the player's business (the plan, section 7): the backbeat held within a decibel or so, with a hand's small differences. No two strokes identical, so no "machine-gunning" either |
| A tone the drum did not have | tune and damp the model (section 7 above) |
| A tail the room did not give | the reverberation fed from the dry stroke alone. This is the reverberation trick, and here it is the natural way: the send takes the close sound, not the room |
| Cutting through a dense band | the equaliser's zones of section 4, and the compressor the director sets |

Proposed as the snare's path in the pop set, each part with its own knob so the ear can judge it:

1. **Top and bottom shares.** The model already has both heads and the wires; the bottom share is
   the wires' brightness. One setting.
2. **The close sound against the overheads and the room** (the plan's three pairs).
3. **No gate and no expander in the natural and dead ways** (the owner, 2026-11-29: "not all pop is
   with a gated snare/gated toms"). The mild expander of `src/snaregate.*` is an option for the tight
   way only; the gated reverberation is the big way's.
4. **Tone:** body near 200 Hz, less at 400 to 800 Hz, a crack zone chosen by ear among the three
   the sources name, air above 8 kHz from the wires.
5. **The compressor** with a slow attack, and a parallel share.
6. **A plate** fed from the close sound: bright, short.
7. **A layer, where the file asks for one.** When a file doubles the backbeat with a clap, the
   clap's first attack is lined up with the stick and it sits under the snare (section 5). The
   player adds no layer of its own.

Not proposed: playing samples. A sampled second snare under the model would be a different
instrument's business, and the later machine and hip hop sets are where layered, identical hits
belong.

## 9. Sources (read 2026-11-29)

- **TG** a drum tuner maker's tuning guide: https://tune-bot.com/tuning-guide/
- **EG** "Engineer's Guide To Tuning and Damping Drums" (2010): https://www.soundonsound.com/techniques/engineers-guide-tuning-and-damping-drums
- **SS** "Getting A Better Recorded Drum Sound" (2018): https://www.soundonsound.com/techniques/studio-sos-getting-better-recorded-drum-sound
- **A1** "Dead Drums: How to Get a Dry Drum Sound" (2025): https://www.thomannmusic.com/blog/dead-drums-how-to-get-a-dry-drum-sound/
- **A5** "5 Ways To Dampen A Snare" (2025): https://blog.andertons.co.uk/learn/5-ways-dampen-snare
- **WT** "Drum tuning": https://en.wikipedia.org/wiki/Drum_tuning
- **SR** "How To Replace & Reinforce Recorded Drums" (2011): https://www.soundonsound.com/techniques/how-replace-reinforce-recorded-drums
- **DR** "Drum replacement": https://en.wikipedia.org/wiki/Drum_replacement
- **IZ** "5 mixing tips for better snare drums" (2022): https://www.izotope.com/en/learn/5-mixing-tips-for-better-snare-drums.html
- **search** summaries of search results only, the pages themselves not read: snare mixing and
  layering tutorials, and forum threads on tuning drums to a song's key. The weakest mark here.
- Not readable (refused): two pages of an instrument marketplace's magazine, on a dry 1970s kit
  and on using drum samples.

---

# Part 2. The shaker in pop

Asked by the owner: "what is the role of shakers in pop". Researched by a sub-agent, 2026-11-29.
Marks: **[web: Sn]** a source in the list at the end of this part; **[memory]** not checked;
**[repo]** this repository's files. S3, S5, S9 and S10 refused to be read, so their claims rest on
search summaries only.

## S.1 History in pop records

- **1955 on, maracas as a rhythm-section voice.** Jerome Green played maracas on Bo Diddley's
  first session (1955) and through 1958, often two or more in each hand; an influence on the
  British R&B groups of the 1960s [web: S1].
- **1960s soul, the tambourine on the backbeat.** Jack Ashford of Motown's house band played
  tambourine on hundreds of records ("I Heard It Through the Grapevine", "You Can't Hurry Love"),
  and maracas and cabasa. The backbeat was reinforced by rhythm guitar and tambourine; between the
  hits on 2 and 4 he added finer patterns [web: S2].
- **Late 1960s rock.** Maracas and shakers overdubbed as a top layer ("Sympathy for the Devil",
  1968) [memory].
- **1970s disco and Philadelphia soul.** A steady eighth or sixteenth hi-hat or shaker over the
  four-on-the-floor kick; the tambourine in sixteenths while the hi-hat marks eighths [web: S3, S4,
  summaries]. Session percussionists (Paulinho da Costa, Lenny Castro, Ralph MacDonald) as a
  standard overdub [memory].
- **1980s programmed percussion.** The first sampled drum machine (1980) had cabasa and
  tambourine among its ten or so voices and quantized to sixteenths [web: S6]. Cabasa and
  tambourine in sixteenths, at one level, exactly on the grid, became a sound of the decade.
- **1990s loops.** Sampled shaker and tambourine loops; a live shaker over a programmed kit [memory].
- **2000s to now.** Shaker loops as the "top" layer; a shaker or tambourine opposite the hi-hat is
  called common practice [web: S7]. In much current pop a soft sixteenth shaker carries the
  subdivision under a sparse hat, or in its place [memory].

Not found: a source with named records for the shaker replacing the hi-hat in recent pop, for the
1990s loops, or for who played shaker on disco records.

## S.2 Musical role

- **It carries the smallest subdivision.** Most often even sixteenths [web: S8]; in eighths it
  reinforces the hi-hat without crowding [web: S9]. Tambourine sixteenths over hi-hat eighths is the
  classic split [web: S4].
- **The accent comes from the hand's two directions.** The on-beat stroke, away from the body, is
  more forceful than the off-beat stroke toward it [web: S11]. Programming recipes built on this:
  - full velocity on every eighth, softer notes between, each set by hand [web: S11];
  - a loudness order within the beat of 1st, 3rd, 2nd, 4th sixteenth [web: S10, summary];
  - maracas: the backward movement as very quiet notes [web: S11];
  - tambourine: constant sixteenths, accents on the beat where the rim is struck [web: S11].
- **Forward and back strokes differ in sound, not only level** [web: S12, summary].
- **Swing from the hand.** Luís Jardim's advice to Ash Soan: "Just let gravity do the swing"
  [web: S13].
- **Ahead or behind.** Double-time percussion slightly ahead of the beat gives urgency in dance
  music; a few milliseconds late, a laid-back feel; the kick stays the reference. No figure given
  [web: S14]. Microtiming research puts pushed and laid-back playing at about 10 to 40 ms [web:
  S15, summary]. A 5 ms shift can be felt and 10 ms heard [web: S5, summary].
- **Against the hi-hat:** doubling it, taking its place, or interlocking; parts should "lock
  together and move around each other" [web: S16]. Tambourine or cabasa go well with the snare
  [web: S16].
- **Against added density:** extra sixteenths can make a beat feel sluggish [web: S17, summary].
- **Where it enters.** An in-or-out element: left out of a verse, brought in for a lift [web:
  S18]. Typical plans: added at the second verse or second chorus [web: S19]; no tambourine in
  verse one, a single hit on beat 4 in verse two, sixteenths in the chorus [web: S5]; a shaker in
  the verse giving way to tambourine in the chorus [web: S20]. All from summaries.

## S.3 The sound and the recording

- **Kinds:** egg shaker, tube shaker, maracas, cabasa, caxixi (one in each hand), tambourine [web:
  S11]. Heavier fillings thud, small hard ones sizzle [repo: `research/shakers.md`].
- **Frequency region.** No measured spectrum found. Advice only: no low end needed; a tambourine
  high-passed near 250 Hz; 6 to 8 kHz cut if harsh [web: S21]. Published model constants put the
  resonances at 3 to 8 kHz [repo: `research/shakers.md` 2].
- **Level.** No source gives decibels. It "shouldn't sit right at the front of the mix" [web: S21].
- **Distance does the mixing.** In one documented session a close-miked egg shaker was "over-dry,
  lifeless" and "spitty"; four to five feet, then a couple more, gave a natural tone that "sat more
  easily in the mix". No compression [web: S23].
- **Compression:** opinions differ; distance first [web: S21]. One producer ducks the shaker
  whenever the hats play [web: S24].
- **Panning:** hi-hat a little off centre, shaker or tambourine on the other side [web: S7]; "a
  noticeable spread, but nothing too extreme" [web: S16].
- **The soft, late attack.** Slow-attack sounds such as the shaker can sound late on the grid;
  "move them back a bit" [web: S16]. A recorded tambourine shake has a small early jingle and a
  larger one on the beat, about 100 ms apart at any tempo [web: S25]. For maracas the seeds' flight
  from the hand's stop to the "chick" is 25 to 60 ms, a calculation [repo: `research/shakers.md`
  3.1]. A longer rise moves the perceived moment later [web: S26].
- Not found: a measured figure for how early players place a shaker.

## S.4 In General MIDI files

- No survey found. From memory: pop files give key 82, 70 or 69 as quantized sixteenths or eighths
  at one or two velocities, and key 54 on the backbeat or in sixteenths in the chorus.
- This repository's collection has 3400 maracas notes, 1500 cabasa and 80 tambourine, mostly bossa
  and Latin jazz [repo: `research/shakers.md`]: little pop test material. Worth a count of key 82
  in the pop files.

## S.5 Suggestions (not findings)

1. **The hi-hat's rule** (`PopDrums.md` 7, point 2): where a file gives the shaker one velocity,
   add the shape; where it has its own, keep it.
   - Sixteenths: the beat strongest, then the "and", the other two light. A start: 0, -6, -3, -6 dB
     (an estimate; by ear).
   - Eighths: the beat about 2 to 3 dB over the off-beat (an estimate).
   - Tambourine sixteenths: the same shape, a stronger accent. A tambourine on 2 and 4 is one stroke
     with the snare, as the clap is.
2. **Forward and back are two strokes.** The model already alternates push and pull. Tie the push
   to the beat by grid position, not by counting notes, so a rest does not flip the hands.
3. **Timing.** The model starts with the flight under way, so the "chick" is on the note. Keep
   that. A lean of a few milliseconds per piece (ahead for dance, behind for slow): **allowed, the
   owner 2026-11-29: "shakers can be moved"**. A start: 3 to 8 ms (an estimate), by ear. The back stroke 2 to 5 ms late (an estimate) as the hand's own swing.
4. **Looser than the hat:** a hand's slowly wandering unevenness, a little more than the hi-hat's.
5. **Level:** low; a starting guess of 6 to 10 dB under the hi-hat (no source), lower in a verse.
6. **Studio sound:** further from its microphone than the kit's close ones, no compression, lows
   removed.
7. **Panning:** opposite the hi-hat, moderate.
8. **With the hat:** where both play the same subdivision, the shaker lighter on the strokes the
   hat also plays.
9. **A shaker the file lacks:** the plan stands, the player adds nothing. The sources would support
   a later option owned by the director (a shaker from the second verse, a tambourine in the last
   chorus): an arranger's choice, not a drummer's.

## S.6 Sources

- S1 https://en.wikipedia.org/wiki/Jerome_Green
- S2 https://en.wikipedia.org/wiki/Jack_Ashford
- S3 https://www.soundbrenner.com/blogs/articles/disco-beat
- S4 https://www.izotope.com/en/learn/6-percussion-instruments-to-spice-up-your-songs-rhythm
- S5 https://www.sweetwater.com/insync/5-ways-to-improve-your-percussion-tracks/ (refused)
- S6 https://en.wikipedia.org/wiki/Drum_machine
- S7 https://www.production-expert.com/production-expert-1/6-killer-hi-hat-programmingnbsptipsnbspfor-musicnbspproducers
- S8 https://www.musicademy.com/?p=3628
- S9 https://www.bax-shop.co.uk/blog/drums/7-awesome-percussion-instruments-for-pop-and-rock/ (not read)
- S10 https://gearspace.com/threads/programming-tambourines.1321298/ (refused)
- S11 https://www.musicradar.com/tuition/tech/how-to-program-authentic-shaker-patterns-638625
- S12 https://www.kvraudio.com/forum/viewtopic.php?p=8751664
- S13 https://producelikeapro.com/blog/ash-soan-at-the-windmill-a-masterclass-in-groove-gear-and-the-golden-age-of-sessions/
- S14 https://craiganderton.org/how-timing-changes-create-the-feel-factor/
- S15 https://duo.uio.no/bitstream/handle/10852/79965/MP3801_01_Camara.pdf?sequence=1
- S16 https://musicradar.com/tuition/tech/9-percussion-programming-tips-546430
- S17 https://themixreview.org/reviews/lunch/
- S18 https://blog.zzounds.com/?p=39622
- S19 https://en.audiofanzine.com/sound-technique/news/a.play,n.23208.html
- S20 https://www.bmi.com/news/entry/percussion-primer-tips-for-adding-hooky-rhythms-to-your-music-tracks (refused)
- S21 https://soundsheavy.pages.dev/recording-basics/recording-shaker-and-tambourine ; https://homerecording.com/bbs/threads/recording-hand-percussion.419897/ ; https://soundshockaudio.com/how-to-eq-tambourine
- S22 https://gearspace.com/threads/shakeher.1270259/
- S23 https://www.soundonsound.com/techniques/session-notes-recording-percussion
- S24 https://www.pressreader.com/australia/future-music-9629/20170112/282089161462121
- S25 https://www.lesswrong.com/posts/xfDrat8yuL94NiqJ9/what-noise-does-a-tambourine-make
- S26 https://link.springer.com/10.3758/s13414-019-01747-y

---

# Part 3. The hand clap in pop

Asked by the owner: "what is the role of hand claps in pop". Researched by a sub-agent, 2026-11-29.
Marks: **[web: n]** a source in the list at the end of this part; **[memory]** not checked;
**[corpus]** counted on the owner's MIDI collection (C.4); **[calc]** worked out. The web sources
are mostly producers' tutorials and one history article, thin on numbers. Most named records and
years in C.1 are from memory.

## C.1 History in pop records

- **Before pop:** a rhythm instrument in gospel and folk music [web: 1].
- **1960s, soul and girl groups.** Real group claps on the backbeat, with foot stamps and
  tambourine, from gospel [web: 2]. The handclapping on the Supremes' "Baby Love" (1964) was
  singled out by critics [web: 3]. The Detroit soul groove leans on tambourine and claps more than
  a rock beat does [web: 4].
- **1970s, disco and funk.** Several people at one microphone, or one group overdubbed [web: 5].
  Disco used claps to strengthen the snare [web: 6]: kick on every beat, snare or clap on 2 and 4,
  a busy hi-hat [web: 7]. "Car Wash" (1976) opens on claps alone; "We Will Rock You" (1977) is
  stamps and claps with no drums [memory].
- **1980, the analog machine clap.** The analog programmable drum machine of 1980 had a clap
  voice; about 12 000 were sold, and it became common when second-hand prices fell [web: 1]. Early
  records: "Sexual Healing" (the clap with reverberation and a little delay), "Planet Rock",
  "Clear", "Sucker MC's" [web: 1]; 1982 to 1983 [memory].
- **Mid-1980s, sampled claps.** Producers recorded and tuned their own [web: 1]. "I Wanna Dance
  with Somebody" uses claps as a counter-rhythm [web: 1]. Claps layered on a gated snare were
  standard in 1980s pop [memory].
- **1990s.** Programmed claps left rock-led pop and stayed in hip hop, house and techno [web: 1].
- **2000s.** Snap music from Atlanta (2005 to 2006) put a finger snap where the snare would be
  [web: 8].
- **2010s.** Claps and snaps so common that critics asked whether pop was "addicted" to them
  [web: 6, summary]. "Royals" (2013) carries its backbeat on snaps [memory].
- **2020s.** No source found on claps in the two reference artists' records. A producer's account
  of "Don't Start Now" covers the drums and never mentions claps or snare layers [web: 9]. A
  breakdown of "Espresso" gives kick on 1 and 3, snare on 2 and 4, eighths on the hi-hat, and no
  word on claps [web: 10]. **The plan's "often with a hand clap on top" (`PopDrums.md` 6a) is
  unconfirmed.**

## C.2 Musical role

- **On 2 and 4, with the snare:** the main use. A clap has a staggered attack and less body than
  a snare, so it adds without duplicating [web: 11].
- **On 2 and 4, in place of the snare:** disco allows "snare or clap" [web: 7]; snap music
  replaced the snare outright [web: 8].
- **Double claps:** traced to 1970s soul, funk and disco [web: 5, summary]. In the collection,
  "Radio Ga Ga" and "Big in Japan" clap on beat 4 and its "and" [corpus].
- **Off-beats:** some files clap on the "and" of each beat, where a tambourine or open hi-hat
  would sit [corpus].
- **Sections:** no source says where claps enter. From memory: at the chorus, in a breakdown
  (claps and voice alone), in the last chorus.
- **Feel:** a clap pulled slightly late makes the drum track lazier; pushed early, more urgent
  [web: 13, 14]. One guide keeps kick and main snare steady and moves only the other voices [web: 14].
- **Snare, clap, tambourine** all mark the backbeat: the snare the body, the clap the 1 to 2 kHz
  crack and the width, the tambourine the top and the subdivision [memory].

## C.3 The sound

- **One clap** lasts about 5 ms in an anechoic room. A synthesizer built on measurements uses one
  resonance per hand shape, at average centre frequencies of 500 Hz (very cupped), 775 Hz (palm on
  palm), 984 Hz (flat, angled), 1355 to 1452 Hz, and 1562 Hz (fingers on palm, flat): all "well
  below 2000 Hz" [web: 15].
- **Cupped and flat.** Cupped hands keep air inside and ring low. Flat hands drive the air out
  fast enough to make a shock, which is much of the noise heard. Loudest: hands at 45 degrees,
  palms partly overlapped [web: 16].
- **For recording:** fingers into the opposite palm give a sharp clap, palm on palm a deeper one
  [web: 17].
- **How many people:** about five, "the more the better", then double-tracked with the group
  further back [web: 17]; or several people overdubbed once or twice [web: 18].
- **The spread in time:** no source gave a measured figure for a real group.
  - The clappers near the microphone clap on the beat, the far ones "more laid back"; standing a
    couple of feet apart front to back gives a "thick, cascading" sound [web: 17].
  - Two feet of distance is 1.8 ms of travel [calc]: the cascade is the people's timing, not the air's.
  - Delay taps of 60 to 120 ms are advised to fake several clappers [web: 18]: a slap echo, not a
    group's spread.
- **Room:** fairly live, the microphone at least 3 feet away and above the hands [web: 17]; or a
  short gated or early-reflection reverberation with about 60 ms of pre-delay [web: 18].
- **Processing:** heavy compression, 10 to 20 dB [web: 17]; a boost between 1 and 2 kHz for snap
  [web: 18]; for tightness, the claps' gate opened by the snare [web: 17].
- **The machine clap:** filtered noise in several short bursts, then a longer decaying tail as
  false reverberation [web: 19, 20]. A 1983 kit design: four bursts 10 to 30 ms apart and one long
  decay [web: 19]. A forum reading of the classic machine's circuit: four bursts about 11 ms
  apart through a band-pass near 1140 Hz, doubted by its own author [web: 21].
- **Against the snare:**
  - Level: no source gives decibels.
  - Timing: start exactly on the snare, then move slightly early or late by ear [web: 22]; "a few
    milliseconds" early in one house tutorial [web: 23]; late for a lazy feel [web: 13].
  - Width: the snare's body in the middle, clap layers to the sides [web: 24, 23, 22].

## C.4 In General MIDI files (key 39) [corpus]

Counted over `~/midifiles`: 4130 files with drums, duplicates not removed, pick-up bars not handled.

- **How common:** 656 files (16 %) have eight or more claps; 78 more have a few.
- **With the snare:** in 303 of the 656 (46 %), over 80 % of the claps fall on a snare stroke. In
  156 (24 %), under 20 % do. 30 files have claps and no snare at all ("Bad").
- **In the bar:** in 292 of 555 files in 4/4, over 80 % of the claps are on beats 2 and 4. Of all
  claps, 58 % are on 2 or 4.
- **Double claps:** 155 files (24 %) have many claps followed by another within an eighth.
- **Velocity:** 307 files (47 %) give every clap one velocity. Where clap and snare coincide the
  median difference is 0; in a quarter of the pairs the clap is 13 or more steps under the snare.
- **Timing:** of 67 669 clap-with-snare pairs, 61 % are on the same tick. About 16 % are off by
  under 35 ms, late 1.5 times as often as early. The rest sit a thirty-second note late (not
  looked into).
- **Sections:** 189 files clap in under a quarter of their drum bars (a section's effect), 254 in
  over three quarters (a voice of the kit).
- **Kits:** some files select the analog or electronic kit; their key 39 is the machine clap.

## C.5 Suggestions (not findings)

1. **A clap with the snare is one stroke.** The first clapper on the snare's stroke, the others
   behind it, none ahead. The player's loosening moves both by the same amount.
2. **Clappers.** The model has four over 0 to 20 ms. The sources point to five, doubled: try five
   to eight, the spread 20 ms or less with the snare and wider (to about 30 ms) when the clap
   stands alone.
3. **Cavities.** The model's 0.7 to 2.2 kHz is higher than the measured 0.5 to 1.6 kHz: consider
   lowering it. Loud claps flatter and higher, soft ones more cupped.
4. **Width.** The snare in the middle, the clappers to both sides.
5. **Level.** Doubling, the clap sits under the snare and adds crack. In a file with no snare the
   clap is the backbeat and gets the backbeat's rule: one level, held.
6. **Room.** Dry, with short early reflections, for the default way. For the big way, the clap
   into the snare's gated reverberation so the two tails close together.
7. **One-velocity files:** the backbeat's small unevenness (about 1 dB).
8. **Double claps and runs:** both claps of a pair equal; the spread narrower in fast runs.
9. **The player adds no claps.** The file's entries by section are the arrangement.
10. **Machine kits:** a file that asks for the analog or electronic kit wants the machine clap.
    This set plays a real group; noted for the later sets.

Not found: a measured spread of a studio clap group; the clap's level against the snare; any
account of claps on the reference records; the 1980 machine's clap circuit from a primary source.

## C.6 Sources

1. https://www.izotope.com/en/learn/music-technology-history-the-electronic-handclap.html
2. https://storymaps.arcgis.com/stories/d1fa82eb2c794588a2fe99d00c59d988 (summary only)
3. https://www.taylorfrancis.com/chapters/mono/10.4324/9780203940907-15/motown-politics-crossover-success-jacqueline-warwick (summary only)
4. https://www.soundbrenner.com/blogs/articles/motown-groove (summary only)
5. https://en.wikipedia.org/wiki/Clapping (summary only)
6. https://www.ajournalofmusicalthings.com/interesting-question-pop-music-addicted-hand-clapping/ (refused; summary only)
7. https://www.soundbrenner.com/blogs/articles/disco-beat (summary only)
8. https://en.wikipedia.org/wiki/Snap_music (summary only)
9. https://www.soundonsound.com/techniques/inside-track-dua-lipa-dont-start-now
10. https://www.musicradar.com/news/sabrina-carpenter-espresso (summary only)
11. https://soundbridge.io/en/how-to-process-and-layer-your-claps
12. https://musicradar.com/news/3-successful-track-arrangements-explained (summary only)
13. https://www.musicradar.com/tuition/tech/how-to-push-or-pull-drum-tracks-to-increase-or-reduce-urgency-639436 (summary only)
14. https://cursa.app/en/page/music-production-fundamentals-building-a-drum-foundation-that-drives-the-track (summary only)
15. https://www.dafx.de/paper-archive/2008/papers/dafx08_52.pdf (Jylhä and Erkut, 2008; table 1)
16. https://physicsworld.com/a/the-physics-of-hand-clapping-heres-how-to-do-it-best/
17. https://bobbyowsinskiblog.com/recording-handclaps/
18. https://www.soundonsound.com/sound-advice/q-how-do-you-record-handclaps
19. https://www.muzines.co.uk/articles/the-synclap/6177
20. https://www.muzines.co.uk/articles/amdek-hand-clapper-kit/7822 (summary only)
21. https://www.kvraudio.com/forum/viewtopic.php?p=8606994
22. https://www.attackmagazine.com/technique/tutorials/layering-claps-snares-tutorial/
23. https://www.musicradar.com/tuition/tech/how-to-add-groove-to-a-house-beat-with-manually-layered-claps-586199
24. https://www.izotope.com/en/learn/layering-drums-benefits-pitfalls-and-techniques (summary only)

---

# Part 4. Microtiming, accents and patterns in pop drumming

Asked by the owner: "research microtimings, patterns, and accentuations in pop drumming".
Researched by a sub-agent, 2026-11-29. Marks: **[web: n]** a numbered source at the end of this
part; **[M]** measured on the owner's MIDI collection; **[D]** computed from the public MIDI files
of a dataset of drummers on an electronic kit (not a published statistic); **[memory]** unverified;
**[E]** an estimate.

## M.1 Short answer

- A good drummer's strokes spread about 4 to 6 ms (SD) around their own mean in the played files
  here, and 5 to 18 ms against a click in laboratory studies. Listeners cannot tell 5 ms from
  quantized, and anything from 20 ms up lowers groove ratings.
- No listening study found random jitter to help. One found slowly drifting (1/f) deviations
  preferred over white jitter of the same size, 64 % to 36 %.
- Systematic offsets between drums are small and not universal. A late backbeat of 1 to 3 % of
  the beat is documented for 1960s and 70s funk and rock, about 0.5 % after 1979. The played files
  here show none (medians within 1 ms).
- **The accent shape is the strong part of the evidence.** Hi-hat off-beat eighths sit about 3 dB
  under the beat; in sixteenths the "e" and "a" about 5 dB under and the "and" 1 to 2 dB under.
  The shape repeats far more strictly than the timing.
- So the loosening should be mostly loudness shape, with little timing. The plan's "no instrument
  is moved against another by rule" is supported for today's studio pop.

## M.2 Microtiming

### M.2.1 Spread of stroke times

| What | Tempo | Spread (SD) | Source |
|---|---|---|---|
| Ten expert drummers, rock pattern, snare against a click, "on the beat" | 64 / 96 / 148 bpm | 14.4 / 9.7 / 7.7 ms; single drummers 5.2 to 17.9 ms | [web: 4] |
| Jeff Porcaro, sixteenth hi-hats, "I Keep Forgettin'" | 96 bpm | interval SD 8.7 ms | [web: 2] |
| Jeff Porcaro, "Rosanna" (no click) | 82 to 87 bpm | interval SD 7.8 to 8.4 ms | [web: 7] |
| 100 recordings, beat intervals from cymbal onsets, rock and pop | | 11.9 ms without a click, 9.2 ms with | [web: 8] |
| Funk trio of studio players, against the grid | 100 bpm | hi-hat 10.3, snare 15.9, bass drum 10.5 ms | [web: 9] |
| Trained musicians against a metronome | 124 to 180 bpm | typically 5 to 15 ms | [web: 1, 3] |
| Electronic-kit dataset, rock, funk, pop, soul beats, against its click | median 110 bpm | hi-hat about 20, backbeat 24 to 26 ms; upper bounds (strokes were rounded to sixteenths) | [D] |
| Played files in the collection (M.5.2) | median 120 bpm | kick 4.3, snare 5.0, closed hat 4.3 ms | [M] |

- In milliseconds the spread falls as tempo rises; as a share of the beat it rises a little: 1.5 %
  at 64 bpm, 1.6 % at 96, 1.9 % at 148 [web: 4].
- An interval SD of 8.7 ms with nearly independent errors means about 6 ms per stroke [E].

### M.2.2 Drift versus jitter

- Porcaro's hi-hat: successive intervals correlate at -0.48, so from stroke to stroke the positions
  jitter and the tempo does not. Beyond about 5 to 8 s the deviations are long-range correlated
  [web: 2].
- Without a click, recordings show a slow correlated drift plus motor jitter, turning over near 8
  beats. With a click the drift goes and the motor part stays [web: 8].
- The limbs share their errors: the error series of hi-hat, snare and bass drum were correlated
  [web: 6].
- **Which humanizing listeners prefer:** a quantized song shifted by 1/f noise or by white noise,
  both SD 15 ms, the same shift for all tracks. Listeners chose the 1/f version in 64 % of choices.
  The quantized version itself was not in the comparison [web: 1].
- The designer of the best-known sampling drum machines said random timing variation, and delaying
  the snare on 2 and 4, never did "much good"; he praised a 54 % swing setting [web: 14].

### M.2.3 Offsets between instruments

- **Against a click, 15 professionals:** at 60 and 120 bpm the hi-hat hand about 2 ms off, snare
  and bass drum about 10 ms ahead; at 200 bpm the hi-hat about 10 ms late. Abstract only [web: 6].
- **Funk trio:** hi-hat -3 ms, snare -4 ms, bass drum -12.5 ms (medians) [web: 9].
- **An instructed "laid-back" snare:** +25, +29, +25 ms against the same drummer's on-the-beat
  take at 64, 96, 148 bpm: constant in ms, not in percent. "Pushed": -39, -46, -26 ms [web: 4].
  Laid-back strokes were also louder (+2.0 dB at 96 bpm) [web: 4].
- **Backbeat delay on records:**
  - 30 classic funk and soul breaks (median 95 bpm): beat 2 slightly late; beat 1 longer than beat
    4 by 1.9 % of a beat, about 12 ms, in 22 of 30 [web: 14].
  - "Funky Drummer": beat 2 late by 2.8 % of the beat [web: 14].
  - Charlie Watts 1967 to 73: beat 2 late by 2.4 % on average, beat 4 by 1.7 %; the rest of his
    career 0.4 % and 0.6 %. From 1980, 8 of 19 tracks have an early beat 2 [web: 5].
  - Ringo Starr +0.9 % (late), Stewart Copeland -0.6 % (early) [web: 22].

### M.2.4 Thresholds

- A displaced note in an even sequence is noticed from about 6 ms for intervals under about 240
  ms, and from about 2.5 % of the interval above that [web: 19, summary].
- Swung sixteenths on a hi-hat: drummers notice 8 to 14 ms; non-drummers 18 to 31 ms [web: 20].
- Which of two instruments is ahead is not heard reliably at 30 ms or less [web: 9].

### M.2.5 Does microtiming help the groove? Mostly no

| Study | Test | Result |
|---|---|---|
| Davies et al. 2013 [15] | patterns with deviations scaled to 0, 5, 20, 40 ms | groove fell with size; 5 ms never differed from quantized; random rated like idiomatic or worse |
| Frühauf et al. 2013 (via [14]) | kick or snare shifted -25 to +25 ms | 0 ms rated best; late better than early |
| Senn et al. 2016 [16] | real funk and swing takes, deviations scaled 0 to 200 % | quantized and original both high; a fitted optimum near 40 % of the played deviations; doubled clearly worse |
| Datseris et al. 2019 [11] | jazz piano deviations removed, doubled | quantized rated more swinging |
| Madison et al. 2011, 2014 [18] | 100 commercial tracks | groove went with beat salience, density and syncopation, not deviation from the grid |
| Senn et al. 2018 [27] | 248 drum patterns, 665 listeners | style and familiarity mattered most; microtiming not significant |
| Hennig et al. 2011 [1] | 1/f against white, SD 15 ms | 1/f preferred |

### M.2.6 Swing

- Sixteenth swing in 30 classic breaks (78 to 138 bpm): mean ratio 1.3, median 1.2, none under 1.0,
  no relation to tempo [web: 14]. A ratio of 1.2 at 100 bpm is about 14 ms [E].
- Machine swing settings as the first note's share of the pair: 50 % = 1:1, 54 % = 1.17, 58 % =
  1.38, 66 % = 1.94 [web: 14].
- "Rosanna": ratio 1.79 where the notation says 2.0 [web: 7].
- The collection [M]: straight played files have no hidden swing (the off-beat hat eighth -0.4 ms
  at the median, 121 files). Played shuffles: median 2.0 at 100 to 130 bpm, 1.94 above.

### M.2.7 Click or no click

- Tempo variation of chart hits: sequenced under 0.2 %, a drummer with a click 0.2 to 0.5 %, no
  click over 0.5 %. The yearly median peaked at 1.51 % in 1972 and stayed under 0.5 % from 1982
  [web: 25].

## M.3 Accentuation

No decibel measurement was found for backbeat spread, ghost-note depth, the open hi-hat, a fill's
crescendo, or verse against chorus. The nearest evidence is velocity data: [D] here, [M] in M.5.

**The dataset** [web: 23, 24]: 13.6 hours, 1150 MIDI files, ten drummers (five professional, over
80 % of the duration), played to a click on an electronic kit; rock the largest style.

**Hi-hat**

- Porcaro's one-handed sixteenths: high, low, medium, low, very high (with the snare), low, medium,
  low. Bar-to-bar correlation 0.88 for loudness against 0.48 for timing [web: 2].
- An accented stroke is struck at about twice the speed of an unaccented one; the stroke before is
  weaker; the interval after is a few percent longer [web: 21].
- Closed hat by sixteenth, mean velocity, 243 rock, funk, pop and soul beat files [D]:

| | Beat 1 (1 e & a) | Beat 2 | Beat 3 | Beat 4 |
|---|---|---|---|---|
| Eighth-hat files | 89 - 57 - | 103 - 60 - | 79 - 63 - | 98 - 64 - |
| Sixteenth-hat files | 85 43 79 57 | 97 52 73 61 | 81 54 79 55 | 92 50 72 59 |
| Funk sixteenth-hat files | 73 35 70 32 | 96 35 62 47 | 69 37 68 36 | 79 37 63 40 |

- So: beats 2 and 4 (with the snare) loudest, then 1 and 3, then the "and"; "e" and "a" at about
  half the beat's velocity.
- One-handed against two-handed sixteenths: no measurement found.

**Snare** [D]: on 2 and 4 the kit saturates (median 127), hiding the spread. Elsewhere the median
is 43: ghost notes at velocity 16 to 45 against backbeats of 105 to 127.

**Kick** [D]: on the beat 76 to 77, off-beat eighths 59 to 69, "e" and "a" 38 to 59.

**Open hi-hat** [D]: most often on the "and" of 3 and of 4; velocity 93 to 99 there, above the
closed hat's off-beat 57 to 71.

**Sections:** in top-10 pop of 2012 to 2021 the change between sections is in layers, not measured
loudness. Verses often start with no drums or one layer; the commonest lift into the last chorus is
the hats going from eighths to sixteenths [web: 29].

## M.4 Patterns

**Corpus studies**

- 4.8 million bars from 48 176 MIDI files: 90 % in 4/4; 34 % of files over 99 % quantized. Three
  quarters of a song's bars repeat another bar of the song; a third repeat the bar before [web: 26].
- 100 top-10 songs of 2012 to 2021: 5.4 patterns and 10 pattern changes a song. Kick most often on
  1 and 3, then four on the floor, then the 3 + 3 + 2 (much rarer) [web: 29].
- Medium syncopation is rated highest for wanting to move [web: 28].

**The grooves per sixteenth** (x closed, o open). Shares are of 153 001 groove bars in the
collection [M].

| Groove | Pattern | Share |
|---|---|---|
| Straight eighths | K `x-------x-------` S `----x-------x---` H `x-x-x-x-x-x-x-x-` | kick 16.1 %, snare 65.7 %, hat 21.8 % |
| Push on the "and" of 2 | K `x-----x-x-------` | 9.4 % |
| Push on the "and" of 3 | K `x-------x-x-----` | 4.6 % |
| Both, with the "and" of 4 | K `x-----x-x-----x-` | 3.3 % |
| Four on the floor | K `x---x---x---x---` | 13.2 % |
| Disco hat | H `x-o-x-o-x-o-x-o-` | 1.3 % |
| Sixteenth hats | H `xxxxxxxxxxxxxxxx` | 3.9 % |
| Open hat before the bar line | H `x-x-x-x-x-x-x-o-` | 2.8 % |
| Half time | S `--------x-------` | 3 files of 2831 |
| 3 + 3 + 2 in sixteenths | K `x--x--x-x--x--x-` | 2.2 % begin so |

## M.5 Measurements on the collection [M]

### M.5.1 The files

5683 files; 2831 parsed and distinct in 4/4 with a drum part; **1913 with the snare on 2 and 4** in
half or more of their bars (1653 straight, 260 shuffle). Median tempo 120 bpm.

### M.5.2 Quantized or played

| Kind | Files | Share |
|---|---|---|
| Quantized (97 % or more of strokes on the grid) | 1187 | 62 % |
| Quantized with a constant shift | 47 | 2 % |
| Partly quantized | 342 | 18 % |
| Played | 313 | 16 % |

- **Machine-made in the plan's sense** (quantized, and kick, snare and hat each at one velocity):
  **364 files, 19 %**.
- Played files with a fine time resolution, deviations from the nearest sixteenth:

| | Files | SD in a file, median (quartiles) | Within ±5 / ±10 / ±20 ms |
|---|---|---|---|
| Kick | 40 | 4.3 ms (2.5 to 5.8) | 79 / 92 / 99 % |
| Snare | 45 | 5.0 ms (3.3 to 7.1) | 73 / 89 / 98 % |
| Closed hat | 47 | 4.3 ms (2.0 to 6.2) | 76 / 93 / 99 % |
| Open hat | 16 | 6.1 ms (1.7 to 9.4) | 71 / 89 / 99 % |

- By tempo: under 90 bpm kick 6.0, snare 7.0, hat 5.7 ms; at 110 to 130 bpm 3.1, 3.6, 4.3 ms.
- **Offsets between drums: none.** Snare minus kick -0.3 ms at the median; hat minus kick 0.0. One
  file in five has an offset over 2 ms either way, with no common direction.
- **Drift or jitter:** successive deviations correlate at 0.19 to 0.25. About a fifth of the
  variance drifts and the rest is stroke to stroke [E].

### M.5.3 Velocity

- One velocity for the drum: kick 38 % of files, snare 33 %, closed hat 26 %.
- **Hat eighths** (540 files with varied velocity): the beat over the off-beat by 15 velocity steps
  at the median, about 2.8 dB. 73 % accent the beat, 23 % are flat, 4 % accent the off-beat. The
  four beats are nearly equal.
- **Hat sixteenths** (140 files), against the beat: "e" -5.1 dB, "and" -1.5 dB, "a" -4.7 dB.
- **Backbeat:** SD in a file 0.55 dB at the median (quartiles 0.2 to 1.3).
- **Stroke to stroke at one position**, played files: kick on 1 and 3 1.0 dB, backbeat 1.3 dB, hat
  on the beat 1.7 dB, hat off-beats 2.1 to 2.5 dB.
- **Ghost notes:** only 61 files have real ones; there about -14 dB against the backbeat (-12 to -19).
- **Kick by position**, against the file's mean (velocity steps): beat 1 +3.9, beat 3 +2.8, the
  "and" of 2 -5.2, the "and" of 4 -6.1, sixteenth pick-ups -6 to -9.
- **Fills:** 11 430 tom fills: 31 % rise, 33 % fall. The files show no crescendo.

### M.5.4 Patterns (1653 straight files)

- Kick on each sixteenth, % of bars: `89 2 15 6 | 20 1 31 7 | 74 3 29 4 | 21 2 23 3`.
- Snare: `8 2 5 3 | 90 2 9 6 | 10 5 8 5 | 90 4 11 7`.
- Timekeeper per bar: hat eighths 42 %, hat sixteenths 8 %, hat quarters 5 %, ride 9 %, none 24 %.
  By file, eighths against sixteenths: six to one.
- **Four on the floor:** 14 % of files in half their bars or more.
- **Fills:** 5.3 % of bars in the median file. 35 % fall in the fourth bar of four (25 % would be
  chance), 18.5 % in the eighth of eight (12.5 %). Tom fills start on beat 1 (33 %) or beat 3 (34
  %): a whole bar or a half. 56 % are followed by a crash on the next downbeat.
- **Crashes:** 54 % on beat 1, with the kick in 93 % of those.

### M.5.5 What the parser does not handle

Drums off the nominal drum channel; any file with one bar not in 4/4 (dropped); a file not played
to its own grid (dropped, not re-fitted); odd-length introductions (they blur the phrase positions);
"played" cannot tell a drummer on pads from a keyboard player or a sequencer's humanize function;
decibels from velocities use the 40 log rule.

## M.6 Suggestions for the player (not findings)

**Timing of a machine-made part**

| | Start | Why |
|---|---|---|
| Kick, snare: each stroke's own chance | 2 ms SD | under the 6 ms threshold; played files 4 to 5 ms in all; ratings best near 40 % of what is played |
| Closed hat: its own | 3 ms SD | slightly looser in files and studies |
| A drift shared by the whole kit | 3 ms SD, moving over 5 to 30 s, never past ±8 ms | the limbs share errors; drift beyond 5 to 8 s; 1/f preferred |
| Strokes on the same sixteenth | within about 3 ms of each other | 3.4 to 3.6 ms in played files |
| By tempo | the full value at 100 bpm and under, three quarters at 150 and over | SD falls from 14 to 8 ms between 64 and 148 bpm |
| The most the ear may ask for | 6 ms SD in all | 20 ms and up lowers ratings in every study |

- Fixed: the tempo, a section's first downbeat (the drift back at zero there), a clap doubling the
  snare.
- What is locked to the kick (the bass) should take the shared drift too, or the drift stay small.
- The plan's "2 to 5 ms" is the right range. "Slowly wandering, not a new random number per
  stroke" is half right: the evidence wants both, a small chance per stroke and a slow drift.
- "A fill leans a little forward": no measurement for or against. 3 ms or less, or left out.

**Offsets between instruments: keep the rule.**

- Records after 1979 show a backbeat delay of about 0.5 % of the beat (2 to 3 ms), under any
  threshold; the played files show none; shifting one drum by 15 to 25 ms rated worse than none.
- The one documented offset is of an era: beat 2 late by 1 to 3 % of the beat in funk and rock of
  1965 to 75. If the dead way wants it: an option, beat 2 late by 1 % of the beat (5 ms at 120),
  beat 4 by half that, never over 10 ms.
- No swing by default also stands. For funk sixteenths a 52 to 54 % setting matches the measured
  breaks: an option.

**Loudness**

| | Start | Evidence |
|---|---|---|
| Hat eighths, off-beat under the beat | 3 dB (try 2 to 4) | files 2.8 dB; dataset 57 to 64 against 79 to 103 |
| Hat eighths, beats 2 and 4 over 1 and 3 | +1 dB | dataset and Porcaro; the files show almost none |
| Hat sixteenths: the "and" | -1.5 dB | files; dataset |
| Hat sixteenths: "e" and "a" | -5 dB, the "a" half a dB over the "e" | files -5.1 and -4.7 dB |
| Hat, stroke to stroke | 1 dB SD | 1.7 to 2.5 dB in played files, less the shape's errors |
| Backbeat spread | 0.5 dB SD, half of it slow | files 0.55 dB |
| Ghost notes | the file's; if a level is needed, 14 dB under the backbeat | files -12 to -19 dB |
| Kick | beat 1 +0.5 dB, beat 3 +0.3 dB, off-beat eighths -1 dB, sixteenth pick-ups -1.5 dB, spread 0.5 dB | files |
| Open hat | level with the closed hat on the beat | dataset; files |
| Fill | no rise by rule, or 1 dB at most | files show none |

- The plan's "the beat a little over the off-beat" is too cautious: 3 dB for eighths and 5 dB for
  the weak sixteenths.
- The accent shape repeats exactly from bar to bar, with only the small spread on top.
- Verse against chorus: no measured loudness difference found; take it from the file's layers and
  the band's level, as the plan already does.

## M.7 Not found or not read

Per-instrument SDs of the 15-drummer metronome study; the 22-drummer instructed-timing study and
its 2022 sequel on timing and intensity in a backbeat pattern (probably the best source for
hi-hat and snare decibels); any measured decibels for ghost notes, backbeat spread, open hat, fills
or sections; any published count of where fills fall; one-handed against two-handed sixteenths;
any recording or file of the two reference artists.

## M.8 Sources

Read in full or nearly so:
1. Hennig et al. 2011, PLoS ONE 6(10): https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0026457
2. Räsänen et al. 2015, PLoS ONE 10(6): https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0127902
3. Hennig 2014, PNAS 111(36): https://pmc.ncbi.nlm.nih.gov/articles/PMC4246955
4. Danielsen, Waadeland, Sundt, Witek 2015, JASA 138(4): https://pure-oai.bham.ac.uk/ws/files/44723836/Danielsen_et_al_2015.pdf
5. Carter & von Appen, "Measuring the Myth": https://tnp.mtsnys.org/vol49-50/carter_von_appen
7. Räsänen et al. 2024, the Rosanna shuffle: https://arxiv.org/abs/2411.06892
8. Sogorski, Geisel, Priesemann 2018, PLoS ONE 13(1): https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0186361
9. Kilchenmann & Senn 2015, Frontiers in Psychology 6:1232: https://www.frontiersin.org/journals/psychology/articles/10.3389/fpsyg.2015.01232/full
11. Datseris et al. 2019, Scientific Reports 9:19824: https://arxiv.org/pdf/1904.03442
14. Frane 2017, Music Perception 34(3): https://shamslab.psych.ucla.edu/wp-content/uploads/sites/57/2017/01/Frane_SwingInBreakbeats_2017.pdf
15. Davies, Madison, Silva, Gouyon 2013, Music Perception 30(5): https://umu.diva-portal.org/smash/get/diva2:698301/FULLTEXT01
16. Senn et al. 2016, Frontiers in Psychology 7:1487: https://www.frontiersin.org/articles/10.3389/fpsyg.2016.01487/full
20. Frane & Shams 2017, JASA 141(6): https://shamslab.psych.ucla.edu/wp-content/uploads/sites/57/2017/06/pdf_archive_JASMAN_vol_141_iss_6_4200_1.pdf
22. von Appen & Carter, "Finding a Fingerprint": https://revuemusicaleoicrm.org/?p=26094
23. The electronic-kit dataset's page and MIDI archive: https://magenta.tensorflow.org/datasets/groove
26. Mauch & Dixon 2012, ISMIR: https://archives.ismir.net/ismir2012/paper/000163.pdf
28. Witek et al. 2014, PLoS ONE: https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0094446
29. Geary 2024, Music Theory Online 30.2: https://www.mtosmt.org/issues/mto.24.30.2/mto.24.30.2.geary.html
30. Open Music Theory, "Drumbeats": https://human.libretexts.org/Bookshelves/Music/Music_Theory/Open_Music_Theory_2e_(Gotham_et_al.)/07%3A_Popular_Music/7.02%3A_Drumbeats
31. de Clercq 2016, Music Theory Online 22.3: https://www.mtosmt.org/issues/mto.16.22.3/mto.16.22.3.declercq.php

Read in part:
10. Senn et al. 2017, Frontiers in Psychology 8:1709: https://www.frontiersin.org/journals/psychology/articles/10.3389/fpsyg.2017.01709/full
21. Dahl 2011 review: https://vbn.aau.dk/ws/files/65339564/Dahl_J_AST_review_submi.pdf
24. Gillick et al. 2019, ICML: https://arxiv.org/pdf/1905.06118
25. Carter & von Appen 2025, Intégral 38: https://theory.esm.rochester.edu/integral/?p=9705
27. Senn et al. 2018, PLoS ONE: https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0199604

Abstract or search summary only:
6. Fujii et al. 2011, Music Perception 28(5): https://keio.elsevierpure.com/en/publications/synchronization-error-of-drum-kit-playing-with-a-metronome-at-dif/
13. Câmara, Nymoen, Lartillot, Danielsen 2020, Music Perception 38(1)
17. Skaansar, Laeng, Danielsen 2019, Music Perception 37(2): https://duo.uio.no/handle/10852/75828
18. Madison & Sioros 2014: https://www.frontiersin.org/journals/psychology/articles/10.3389/fpsyg.2014.00894/pdf
19. Friberg & Sundberg 1995, JASA 98(5)

The agent's scripts (scratch, temporary): `micro/scan.py`, `micro/an1.py` .. `an5.py` and
`gmdstat.py` under this session's scratch folder.

## M.9 The owner's pasted notes on hi-hat microtiming, against the above

Pasted by the owner on 2026-11-29: an assistant's summary of where the hi-hat sits in pop, by
style. It names no sources and its numbers are round. Each claim is set here against what part 4
measured or read. "Files" is the 1913-file count of M.5.

| The notes say | What the evidence here says | For the pop set |
|---|---|---|
| Dance-pop and synth-pop: the hi-hat dead on the grid | Agrees. Sequenced hits vary in tempo under 0.2 % (M.2.7); 62 % of the files are fully quantized | For a four-on-the-floor or synth-led piece the loosening is at its smallest: the hat's own chance 1 to 2 ms, no lean |
| Pop-rock: the hat 5 to 15 ms ahead | Not supported. Against a click the hat hand was about 2 ms off while snare and kick were about 10 ms ahead, so the hat was the *later* one (M.2.3). A funk trio's kick led its hat by 9.5 ms. Files: hat minus kick 0.0 ms | Not taken. A matter for the rock set, to be looked at again there |
| R&B-pop and neo-soul: the hat 15 to 35 ms behind | The size is real for a deliberately laid-back take: drummers asked to play laid back sat 21 to 29 ms late (M.2.3). But that was the whole pattern against a reference, not the hat against its own kick, and a single drum shifted 15 to 25 ms rated worse than unshifted in listening tests (M.2.5) | Not in the default way. Belongs to the R&B and hip hop sets, as the whole kit's lean against the band |
| Indie: on-beats early, off-beats late, loose | No measurement found | Not taken |
| Straight eighths: the beats centred, the "ands" a few ms late | Partly. After an accented stroke the next interval is a few percent longer (Dahl, M.3), which puts the stroke after an accent late by about that much. The files show none (off-beat -0.4 ms at the median, 121 files) | **Worth a small trial:** the stroke after an accented one late by 1 to 2 % of the interval (2 to 5 ms for eighths at 120). It comes from the accent, so it belongs with the accent shape |
| Two-handed sixteenths: the weak hand a little late | No measurement found (M.7). The files show none ("e" +0.3 %, "a" -0.1 % of a sixteenth) | Plausible and cheap: with the weak sixteenths already 5 dB softer, 1 to 3 ms late could be tried by ear. No evidence either way |
| The "drunk" feel: every second sixteenth 20 to 40 ms late | This is swing by another name. At 100 bpm it is a 57 to 63 % setting; the measured breaks sit at ratios 1.2 to 1.4, which is 14 to 25 ms there (M.2.6) | The plan's "no swing by default, 52 to 54 % as an option" stands for pop. The stronger figure is for the hip hop set |
| The hat "a fraction of a millisecond" before the snare, to keep both clear | Not supported. A fraction of a millisecond is far under what is heard as timing (6 ms, M.2.4). Files: hat minus snare 0.0 ms; strokes on the same sixteenth differ by 3.5 ms at random, in no fixed order | Not taken |
| Under a fast, syncopated vocal the hat is kept nearer the grid | No source, but it is the plan's listening drummer (section 7, point 7) | **Taken as a rule to try:** while the lead is busy, the hat's looseness is halved and its level a little lower |

What stays as it was: the kit's drums are not leaned against each other by style in this set. The
notes' two ideas worth trying are both small and tied to things already planned: the stroke after
an accent a touch late, and the hat tightened under a busy voice.

## M.10 The owner's pasted notes on kick and bass, against the above

Pasted by the owner on 2026-11-29: an assistant's outline of timing and expression in the bass
drum and the bass line, and how they should change with mood, activity, texture and harmony. No
sources, round numbers. Set against what part 4 measured, and against this project's own rules.

| The notes say | What stands against or for it | For the pop set |
|---|---|---|
| Ahead by 5 to 15 ms: urgency. Behind by 10 to 30 ms: weight | The sizes fit what drummers do when asked: laid back +21 to +29 ms, pushed -26 to -46 ms (M.2.3). That is the whole pattern against a reference | A lean of the whole rhythm section against the rest is a real device. Not in the default way; for the later sets and for a director that knows the mood |
| The kick on the grid, the bass 5 to 20 ms late, so the kick's attack is clear first | Against it: the bass on the grid was mostly preferred over any offset from -80 to +80 ms (M.2.5). A low note's attack is slow and is heard late already, so players start it early; this project's double bass plays ahead by the wave's length for that reason | Not taken. The bass shares the kick's drift (M.6) and keeps its own rule |
| Short notes leave space and bounce; long ones give weight | Common practice [memory]. No measurement sought | The bass player's articulation, not the drummer's |
| Ghost kicks at 30 to 50 % velocity on sixteenths before a downbeat | The dataset has the kick's "e" and "a" at velocity 38 to 59 against 76 on the beat: 50 to 78 % (M.3). The files' pick-ups are only 6 to 9 steps under the mean | The file's ghost kicks are played as written, kept soft. The player adds none |
| A falling pitch on the kick's attack; slides in the bass | The drum models have the fall from the heads' stretching | Nothing to add |
| By mood (four quadrants of pleasant or not, excited or calm): pushed and tight for euphoric, far behind for melancholy, lopsided swing for warm and calm | No study found that measures this. The director here knows a ballad, jazz and an amplified band, not a mood | Not built on. If the director ever judges mood, the first use would be the whole section's lean, by ear |
| Sparse passages: timing is exposed, and wide shifts (20 to 40 ms) carry the feel | Half right. In a sparse pattern a shifted stroke is *harder* to notice (14 ms against 8 ms in a dense one, for drummers, M.2.4), so more freedom is tolerable there. Nothing shows that 20 to 40 ms is wanted | See below |
| Dense passages: within 0 to 5 ms of the grid | Agrees with the measurements: tighter at faster tempos and in fuller textures; from 20 ms up every listening test rated worse | See below |
| Dry, sparse sound: fine nuance is heard. Wet, saturated sound: lock to the grid | Plausible: reverberation and distortion blur attacks. No measurement found | With the studio sound of this set (dry, close) the small loosening is audible, which is the point of it |
| Simple harmony: a busy, playful bass. Complex harmony: roots and fifths, long notes, dead centre | An arranger's rule about which notes to play | Not the player's: the file's notes are played |

**What is taken: the loosening follows the activity.** It ties to the owner's decision that the
director reads the activity for the compressor, and to the busy-voice rule of M.9:

- A full passage (many parts, sixteenths in the percussion, the voice busy): the timing at its
  tightest, each stroke's own chance 1 to 2 ms and the shared drift halved.
- A sparse passage (few parts, no fast subdivision): the full values of M.6, and the accent shape
  and the stroke-to-stroke loudness carry more of the feel.
- Never beyond M.6's limit of 6 ms in all: the notes' 20 to 40 ms has no support here.

## M.11 The owner's pasted notes on the backbeat, against the above

Pasted by the owner on 2026-11-29: an assistant's outline of timing and expression in the snare,
claps, snaps and rim strokes, by mood, activity, texture and harmony. No sources, round numbers.

| The notes say | What stands against or for it | For the pop set |
|---|---|---|
| A laid-back snare 10 to 35 ms behind 2 and 4: weight. A pushed one 5 to 15 ms ahead: urgency | Drummers asked for it play 21 to 29 ms late and 26 to 46 ms early (M.2.3). On records the late backbeat is 1 to 3 % of the beat (6 to 18 ms at 100) in funk and rock of 1965 to 75 and about 0.5 % after 1979. Listening tests: unshifted rated best, late better than early (M.2.5). Files: none | As M.6: not in the default way; an option of the dead way at 1 % of the beat, never over 10 ms |
| The backbeat is a stack (snare, claps, snaps) with attacks spread over 5 to 30 ms | Agrees with what a clap is: a group over some tens of ms; the machine clap is four bursts 10 to 30 ms apart (C.3). Our three pairs of hands spread 2.5 to 12 ms | Built, in the clap itself |
| Claps or snaps 10 to 25 ms *before* the snare: a lead-in that makes the backbeat larger | Tutorials: start together, then move early or late by ear; one says "a few milliseconds" early (C.3). Files: 61 % of clap-and-snare pairs on the same tick; of the rest a late clap 1.5 times as often as an early one (C.4) | **An open point for the ear, now with a concrete form:** today the first clapper lands on the note and the others after it. The other choice is the group *centred* on the note, its first hands a few ms before the snare. One knob would set where in the group the note falls |
| The left clap 5 to 12 ms before the right, for width | The clappers stand at different places and land at different times already | Built |
| High-tuned snares speak and stop quickly; low, damped ones take more time | Agrees with part 1 (tuning and damping) | The plan's step 3 |
| Short gated tails punctuate; long tails stretch into the next beat | The owner: gating is the big way's only | Decided |
| Sparse passages: wide timing, loose flams; beat 2 softer and beat 4 accented | The two backbeats differing in loudness: not found in any measurement here (the dataset's snare saturates; the files' backbeat spread is 0.55 dB in all) | See below for the first half; the second is not taken without evidence |
| Dense passages: the backbeat within 0 to 5 ms, the stack's spread narrowed to 5 to 10 ms | Agrees with M.10's rule, and with the owner's own for the clap: "more same timing when energetic, less coherently when 'laid back'" | See below |
| In a thick mix, a reverberation delayed 20 to 40 ms lets the dry stroke through first | Engineers' common practice [memory]; a clap source gives about 60 ms (C.3) | **Taken:** the snare's plate (part 1, section 8) gets a pre-delay, 20 to 40 ms to start |
| Simple harmony: vary the backbeat from bar to bar (delay beat 4 more, swap snaps and claps) | An arranger's or producer's choice | Not the player's: it adds and swaps nothing |
| Complex harmony: a shorter, drier, tighter backbeat | No measurement found | Not built on |

**What is taken: the clap's feel comes from the activity.** The clap model takes a "tight" value
that nothing sets yet but the key's velocity. With M.10's rule it has a source: a full, loud
passage gives the tight end (2.5 ms), a sparse or soft one the loose end (12 ms). The snare under
it stays where the kit's small loosening puts it; clap and snare move together.

## M.12 The owner's pasted notes on the timekeepers, against the above

Pasted by the owner on 2026-11-29: an assistant's outline of timing and expression in the hi-hat,
shaker and tambourine, by mood, activity, texture and harmony. No sources, round numbers. Of the
four pasted outlines this one agrees most with what was measured.

| The notes say | What stands against or for it | For the pop set |
|---|---|---|
| Straight is 50 : 50; a slight swing of 52 to 56 % keeps a part from stiffness | The measured breaks: median ratio 1.2, which is 54.5 %; a drum machine's designer praised 54 % (M.2.6). The straight played files here have no hidden swing | The plan stands: none by default, 52 to 54 % as an option |
| Only the "e" or only the "a" shifted, the eighths straight | No measurement found | The later R&B and hip hop sets |
| Accents on the quarters ground the time; on the off-beats they lift | Files: 73 % accent the beat, 4 % the off-beat (M.5.3) | The beat accent is the default shape; a file that accents the off-beats keeps its own |
| Loud, soft, medium, soft across four sixteenths, as the wrist rebounds | **Agrees with the measurements:** the beat, the "e" 5 dB under, the "and" 1.5 dB under, the "a" 5 dB under (M.5.3); Porcaro's high, low, medium, low (M.3) | The shape of M.6, confirmed from a third side |
| A hi-hat's attack is immediate; a shaker's or tambourine's grains gather over 15 to 50 ms. Lining up the peak, not the first grain, with the grid is what sounds on time | Agrees with part 2: the maracas' seeds fly 25 to 60 ms, a tambourine's two jingles are about 100 ms apart (S.3). Our shaker starts with the flight under way, its "chick" on the note | Built |
| The moment an open hi-hat is closed onto the next stroke shapes that stroke | Our hi-hat rings from an open stroke (key 46) until a closed one (42) or the foot (44) closes it, and the closed stroke shuts the foot first (`src/hihatinst.h`). So the closing falls on the next hat stroke, wherever the file puts it | **To check in step 4:** how long before its own stroke the foot closes, and that an open hat before a backbeat is shut on the backbeat even when no hat stroke is written there |
| Each stroke a little different in pitch and place (5 to 15 cents, the stick moving between bow and edge) | A sampled set's "round robin" stands in for what a model does by itself: the plates are where the last stroke left them. Whether the stick's place varies from stroke to stroke in our hi-hat was not checked | **To check in step 4,** with `research/stroke_placement.md` |
| By mood: pushed 2 to 6 ms for euphoric, 10 to 25 ms behind for melancholy, 55 to 62 % swing for warm and calm | No study found; the director judges no mood | Not built on |
| Sparse passages: the timekeepers thin out to quarters or eighths; a shaker may drag 20 ms | Thinning changes the notes: the file's are played. The shaker's lean is allowed by the owner; the sources say "a few milliseconds" (S.2), these notes 20 | The shaker's lean: 3 to 8 ms to start, up to 20 ms in a slow, sparse piece if the ear wants it |
| Dense passages: within 0 to 3 ms, one steady velocity curve | Agrees with M.10's rule and with the accent shape repeating exactly (0.88 from bar to bar, M.3) | The rule already taken |
| In a thick mix the timekeepers are filtered up, above 6 to 8 kHz | A mixer's device. No measurement sought | Not in the first version |
| Simple harmony: rolls, barks and changing patterns for interest. Complex harmony: a plain, even ostinato | An arranger's choice of notes | Not the player's |

Nothing new is taken from these notes; they confirm the accent shape, the shaker's late-gathering
attack and the tight-when-full rule, and they name two things about the hi-hat to check when its
pop settings are made: the closing of an open hat, and the stick's place from stroke to stroke.

## M.13 The owner's pasted notes on syncopation and "ear candy", against the above

Pasted by the owner on 2026-11-29: an assistant's outline of ghost notes, added percussion and
rhythmic chord stabs, by mood, activity, texture and harmony. No sources, round numbers. Most of it
concerns other players (guitar, keyboards) or the producer's added sounds.

| The notes say | What stands against or for it | For the pop set |
|---|---|---|
| Ghost notes at 15 to 35 % of full velocity, felt more than heard | The dataset: ghosts at velocity 16 to 45 against backbeats of 105 to 127, so 13 to 40 % (M.3). The files with real ghosts: 0.45 of the backbeat's velocity, about 14 dB under (M.5.3) | Agrees. The file's ghosts are kept that far under; 14 dB where a level must be chosen |
| Ghost notes and low hand-drum strokes 10 to 30 ms late on the "e" or "a" | No measurement found. The files show the weak sixteenths on time (M.2.6). A ghost that is the stick's rebound (Purdie, M.3) comes when the stick comes down again, which is physics, not a lean | Not taken |
| Stabs and cowbell or wood-block strokes 5 to 20 ms ahead of the off-beat | No measurement found | Other players; not taken for the percussion |
| Where a conga, bongo or cowbell is struck changes from stroke to stroke, making one voice a small melody | Built: the hand drums have their open, muted and slapped strokes on their keys, the cowbell its four tones, and a percussion note here is a request that the player answers with a gesture of its choosing | Nothing to add |
| Percussion panned hard left and right with different timing each side | A mixer's device | Not in the first version |
| Sparse passages: these details come forward, loosely timed, in the gaps of the voice. Dense: they simplify and lock to the grid | The same rule as M.10 to M.12. Simplifying changes notes: the file's are played | The rule already taken |
| By mood, by texture, by harmony | As before: no measurements; choices of notes and of mix | Not built on |

Nothing new is taken. It confirms the ghost notes' level.

## M.14 The five pasted outlines together

What they gave, set against the measurements:

- **One rule, from all five: tight where the band is full, freer where it is sparse.** Taken for
  the kit's timing, for the hi-hat under a busy voice, and for the clap's spread.
- **Confirmed:** the sixteenth accent shape (loud, soft, medium, soft), the ghost notes' level,
  the shaker's late-gathering attack, a mild swing of about 54 % as an option, layered backbeats
  spread over some tens of ms.
- **New and taken:** the silence before a downbeat kept clean; a pre-delay on the snare's plate;
  where the note falls within the clap group; two checks on the hi-hat (closing an open hat, the
  stick's place).
- **Not supported by anything measured here:** leaning one drum against another by 10 ms or more
  as a default (the hat ahead, the snare behind, the bass behind the kick, claps well before the
  snare, ghosts late); shifts of 20 to 40 ms in sparse passages; the two backbeats at different
  levels.
- **Outside this set:** everything by mood (the director judges none), everything that changes
  which notes are played, and the mixer's filtering and panning.

## M.15 The owner's pasted notes on fills, risers and dropouts, against the above

Pasted by the owner on 2026-11-29, the sixth outline: how fills, swells and silences shape the
moment before a section's first beat. No sources, round numbers.

| The notes say | What stands against or for it | For the pop set |
|---|---|---|
| A fill that rushes (5 to 25 ms over the bar) throws the music into beat 1; one whose last two strokes drag (15 to 40 ms) makes the kit heavy | No measurement was found for or against a fill's lean (M.6). Drummers are known to rush fills [memory] | As M.6: 3 ms or less, or nothing, until the ear asks |
| A fill grows from 40 % to 100 % velocity, steeply at the end | The files: of 11 430 tom fills 31 % rise and 33 % fall (M.5.3). But machine-made files give a fill one velocity, so they cannot show it | A small rise stays allowed (1 dB, M.6). A long snare roll into a chorus is a different thing from a tom fill and may want more: to try on the demo's beat 14 |
| A swell (noise, a reverse cymbal) is cut 15 to 60 ms before beat 1: the gap makes the downbeat sound louder | No measurement. It is the same idea as the jazz drummer's swirl stopping before a lift (`JazzDrumming.md` 4) and the open beat before the final note, which is built | **Taken into the rule of the clean silence** (the plan, section 7, point 6a): a cymbal swell, a roll or an opened hi-hat ends a little before a section's first beat, a sixteenth at most, not on it |
| A stop: everything and every reverberation tail cut, so the silence is dead | True of our studio sound too: the snare's plate would ring on through a stop | **Taken:** in a stop the added reverberation is shut with the drums, not left to ring |
| Coming back in 10 to 20 ms early, or the whole band 15 to 30 ms late after the silence | No measurement; and late entries of that size rated worse wherever they were tested (M.2.5) | Not taken |
| Sparse passages take a small cue (one soft tom stroke); full ones need a bold one (a full stop, a loud fill) | A choice of notes: the file's are played | Not the player's |
| By mood, by texture, by harmony | As before | Not built on |

To M.14's summary this adds two details of the clean silence: a swell ends just before the
downbeat, and the reverberation is shut during a stop.

## M.16 The owner's pasted notes on the bass groove

Pasted by the owner on 2026-11-29, the seventh outline: the bass line's timing, notes and tone by
mood, activity, texture and harmony. No sources, round numbers. It is about the bass players, not
the drum set; filed here because it is the kick's partner, and so that the series is in one place.

| The notes say | What stands against or for it | Here |
|---|---|---|
| The bass on the grid or 2 to 8 ms ahead for dance music; 15 to 35 ms behind for a heavy, sad feel; the weak sixteenths 15 to 25 ms late for a warm one | As M.10: the bass on the grid was preferred over any offset tested. A low note is heard late already, which is why this project's double bass starts early by the wave's length | No lean by mood. The bass shares the kit's small drift (M.6) |
| Dense passages: within 0 to 5 ms, plain patterns locked to the kick. Sparse: freer, more of the line's own shape | The same rule as M.10 to M.15. Changing the pattern changes notes: the file's are played | The tight-when-full rule applies to the bass as to the kit |
| In a dense or wet texture the notes are shorter, so the low end does not build up; in a sparse one they ring | No measurement sought. **This one the players here could do:** the director already marks a quantized file's note lengths as the notation's, "free to articulate" (`src/director.h`, `gridded`) | An idea for the bass players, outside this plan: in a gridded file, shorter bass notes where the band is full, fuller lengths where it is sparse |
| In a dry texture the string's noises (slides, buzz, finger or nail) carry expression | The bass models have their own research notes (`research/pick_bass.md`, `fretless_bass.md`, `slap_bass_*.md`) | Not this plan's |
| Which notes: octave jumps and passing tones for joy, pedal tones and semitones for tension, roots and fifths under fast harmony | An arranger's or composer's choices | Not the players': the file's notes are played |
| Ducking the bass under each kick | Section 11 of the plan: left to the later sets | Not in this set |

Nothing is taken for the drum set. One idea is left for the bass players: note lengths that follow
the band's activity in a quantized file.

## M.17 The owner's pasted matrix: each layer acting on each

Pasted by the owner on 2026-11-29, the eighth piece: the five layers of M.10 to M.15 set against
each other, twenty-five statements. No sources. Its numbers are those of the earlier outlines
again (the bass 5 to 20 ms behind the kick, the snare 15 to 35 ms late, claps 10 to 25 ms early,
fills rushing or dragging); said a second time they are no better supported, and the verdicts of
M.9 to M.16 stand. What it adds is how the layers bear on each other. The statements that touch
the drum set:

| The matrix says | Against the measurements and the plan |
|---|---|
| The kick leaves beats 2 and 4, or is softer there, so the snare comes through | The files do not show it: the kick on 2 and 4 is at the file's mean velocity, and on those beats in a fifth of all bars (M.5.3, M.5.4). No measurement of a dip. Could be tried by ear on the four-on-the-floor demo beats |
| The backbeat shuts an open hi-hat on 2 and 4 | The check already named for step 4 (M.12) |
| Clap and tambourine share the 2 to 5 kHz range with the snare and must merge into one stroke | Already the rule: a clap or a tambourine on the backbeat is one stroke with the snare (S.5, C.5) |
| Ghost notes on the sixteenths just before 2 and 4 fall into the backbeat like grace notes | A pattern the files have (the snare's "a" of 1 and of 3 in 3 to 5 % of bars, M.5.4). Played as written |
| The backbeat on 4 is often the first stroke of a fill | The files: tom fills start on beat 1 (33 %) or 3 (34 %), on 4 in 14 % (M.5.4). So less often than a whole or half bar |
| Hats going from eighths to sixteenths, or opening, lift the music into a new section | Agrees with the one corpus study read: the commonest lift into a last chorus is exactly that (M.3). It is in the file's notes |
| A gap of 20 to 50 ms before the crash and the hats come back on beat 1 | The clean silence, already taken (M.15) |
| The low drums' pulse is what a hi-hat's swing is heard against | A way of saying that swing is a ratio within the beat. Nothing to do |

Nothing new is taken. One thing is added to the list of what to try by ear: the kick a little
softer where it coincides with the backbeat.

## M.18 The owner's pasted notes on locking a bass groove

Pasted by the owner on 2026-11-29, the ninth piece: a player's advice for pop, funk and hip hop
bass. No sources. About the bass players, like M.16; filed with the rest.

| The notes say | Against what is known here | Here |
|---|---|---|
| Land firmly on beat 1; the root on downbeats, the octave on off-beats, the fifth on 3, the flat seventh for pull; dead notes on the sixteenths between | A player's and an arranger's craft. Which notes: the file's | Not the players' to choose. A file's dead notes should sound as dead notes |
| Jazz walking bass leans ahead; pop sits dead centre; funk 5 to 15 ms late on the backbeats but exact on 1; hip hop and neo-soul 15 to 35 ms or more behind, with heavy sixteenth swing | Jazz ahead agrees with this project's double bass rule. Pop dead centre agrees with M.10 and the files. The funk and hip hop figures have no measurement here; they are for those sets | For pop: on the grid with the kit's small shared drift. Nothing changes |
| With a quantized kick, the bass 5 to 10 ms behind lets the kick's attack through | As M.10 and M.16: not supported; a low note is heard late as it is | Not taken |
| **Cut the note just before the snare on 2 and 4, so the snare has clean space** | No measurement sought. Concrete, and within what the players may do in a quantized file, whose note lengths the director marks as free to articulate | Added to the idea of M.16 for the bass players: release before the backbeat |
| Downbeats at 80 to 90 % velocity, ghost notes at 20 to 30 %, full velocity only for the odd octave pop or accent | Close to what was measured on drums (ghosts at 13 to 40 % of the backbeat, M.3) | A file's own velocities are played |
| Both hands mute what should not ring | The bass models' own matter | Not this plan's |

Nothing for the drum set. The idea left for the bass players now has two parts: in a quantized
file, shorter notes where the band is full (M.16), and a release just before the backbeat.

## M.19 The owner's pasted notes on compression in modern pop

Pasted by the owner on 2026-11-29, the tenth piece: how today's pop records are compressed. Its
sources are a forum's commenters and a mixing site; neither was read here. The makes it names are
left out, each unit called by its kind. The practices are the common ones of the trade as far as
is known here, but only the last column's measurements were made.

| The notes say | Against what is known here | Here |
|---|---|---|
| Several compressors in series and in parallel, each doing a little, not one doing all | Common practice. A single unit asked for 10 dB or more is heard working (pumping, dulled attacks); two of 3 to 5 dB each are not | The form to build: stages, none of them working hard |
| The voice first levelled by hand (the loud syllables turned down before any compressor) | Common practice. Our singers are synthesized: the level of each note is known before it is sung | The cheapest stage of all here: the singer's notes evened in the plan, before any compressor |
| Then a slow optical leveller (a valve unit with a light cell: attack about 10 ms, release from 60 ms to seconds, depending on the programme) for a smooth even level and warmth | The kind is well described: its release is two-stage and slows the longer it has worked | A slow leveller on the singer: release in two parts |
| Then a fast transistor (FET) unit to catch the consonants and peaks the slow one misses (attack well under a millisecond) | Common practice | A fast stage after the slow one, on peaks only |
| In all sometimes about 20 dB of gain reduction on a pop voice | Hearsay (the forum). Plausible as the sum over stages and buses, not as one unit's work | Not a target. The measure is the result: the voice's level steady against the band |
| Parallel compression (a hard compressed copy mixed under the plain signal) and upward compression (quiet breaths and word ends lifted, the peaks left alone) | The two are nearly one thing: a compressed copy under the plain one raises what is soft and leaves the loud almost as it was | The way for the kit too: the soft strokes and the tails come up, the stroke's top stays |
| Drums and bass: a VCA unit; attack about 10 to 20 ms so the stroke's start passes before the gain falls | Common practice. Agrees with the recordings: the bass drum's click and first 20 ms stand 12 dB over the band, then the punch is 10 dB down by 50 ms (`PopDrums.md` 6b) | The kit compressor's attack: 10 to 20 ms. Its release within the time to the next stroke |
| The whole mix: gentle ratio, soft knee, a couple of dB, to bind the parts without flattening the strokes | Common practice | A last gentle stage over the band, in pop only |
| Attack and release decide whether a stroke keeps its snap or sits in the groove | True by the mechanism: the attack sets how much of the start passes; the release, whether the gain is back by the next stroke | The release follows the tempo: back within an eighth |

**Measured on the two reference recordings** (`PopDrums.md` 6b; music only, the lead-in and fade
left out):

| | "Levitating" | "Espresso" |
|---|---|---|
| Peak over average level | 11.1 dB | 10.9 dB |
| Level over 3 s, from the quietest tenth to the loudest twentieth of the song | 2.0 dB | 2.3 dB |
| Level over 0.4 s, the same | 4.2 dB | 4.0 dB |
| The band's middle (300 to 700 Hz) under a bass drum stroke | no dip | no dip |

So a verse and a chorus differ by about 2 dB, and nothing ducks under the bass drum: even and
forward without pumping, as the plan's section 6a had it from memory.

**Taken for the plan** (`PopDrums.md` 6c): compression in pop is three small stages, not one: the
kit (decided), the singer, and a gentle one over the whole band. Each is set by the director from
the activity. Not taken: any figure of total gain reduction.
