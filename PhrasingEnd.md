# PhrasingEnd.md — ending a phrase with grace, instrument by instrument

How every instrument pajupilli builds makes a proper ending of a musical phrase: what the
instrument's own playing culture expects, what the big pedagogues say about phrase ends, what
depends on *what kind of phrase* it is, and what the code does today — instrument by instrument, in
General MIDI program order (`instrumentList()`, `src/midifile.cc:1174`; `./pajupilli -inst`),
then the non-GM variants, then the gaps worth filling.

Companion documents: `Phrases.md` (the joins between phrases), `Phrasing.md` (velocity as
information, the per-instrument status table), `Breathing.md`, `Hairpins.md`, `VolumeLines.md`,
`Ornaments.md`. The phrase-end machinery itself lives in the director: every note carries
`kCuePhraseEnd` (`src/director.h:52` — *1: the last note of a phrase (it tapers; a breath follows);
2: of the piece's last phrase*), set at `src/director.cc:1886`.

---

## 1. What an ending is: the grammar of a phrase's last notes

A phrase is "a substantial musical thought, which ends with a musical punctuation called a cadence"
(Wikipedia, *Musical phrasing*; *Phrase (music)*). An ending is not one gesture but a small grammar,
and the grammar has four parts:

1. **The cadence itself** — the harmonic/melodic close. The four kinds (Wikipedia, *Cadence
   (music)*, after Caplin):
   - **Authentic (V–I)**, perfect or imperfect. The PAC "achieves complete harmonic and melodic
     closure" (Caplin, *Theory of Formal Functions*, quoted there). This is a **full stop**.
   - **Half (…–V)**: "sounds incomplete or suspended … calls for continuation." This is a **comma**.
   - **Plagal (IV–I)**: the "Amen" cadence; Caplin disputes it as a true classical cadence — it is
     usually a postcadential codetta. Soft, churchly, **settling**.
   - **Deceptive / interrupted (V–VI)**: "the most important irregular resolution … the 'hanging'
     feeling it invokes." A **surprise**: the phrase does not stop, it turns.
   Plus the rhythmic and metric readings: a **metrically accented cadence** (final note on a strong
   beat) is "stronger and of greater structural significance" than an **unaccented** one (the final
   note postponed, e.g. after a long appoggiatura). The old terms *masculine/feminine* cadences are
   now avoided (McClary, *Feminine Endings*).
2. **The form the cadence completes.** Caplin's formal functions: a **sentence** is
   presentation–continuation–cadence (the ending *is* the cadence after the continuation); a
   **period** pairs an **antecedent** (ending in a weaker, usually half, cadence — a question) with a
   **consequent** (ending in the authentic cadence — the answer). The antecedent's ending must *sound
   open* or the answer will feel redundant; the consequent's must *sound closed*. This is the single
   biggest dependence of the ending on **the kind of phrase** (see §3).
3. **The release.** How the last sound lets go: a **taper** (diminuendo, the sound melting), a
   **lift** (the hand/breath/bow raised, the sound stopped but the air or string still moving), a
   **cut** (a stopped, dry end), or a **let-ring** (the sound released to decay — pedal, damper off,
   string open). Which one fits depends on the instrument's physics (§4) and the phrase's kind.
4. **What comes after.** The breath or silence that follows is part of the ending (`Phrases.md`:
   Breath, Lift, Long breath, Fused, Elided, Overlapped). A phrase that ends and then *fuses* into
   the next has a different ending from one that ends on a full breath.

Edward Lowinsky's line, quoted in the cadence article, frames why this matters: the cadence was the
**"cradle of tonality"** — the ending is where a phrase proves what key it was in, and where the
listener decides whether the thought was complete.

---

## 2. What the big masters say about phrase endings

The pedagogy tradition is unanimous that the ending is the most important moment of a phrase, and
they disagree mainly about *how* to let go. What follows is the settled doctrine, attributed to the
treatises and schools it comes from; where a line is a paraphrase of a well-known teaching rather
than a quotation, it is marked as such.

**The eighteenth century — the phrase as a sentence.** C.P.E. Bach, *Essay on the True Art of
Playing Keyboard Instruments* (1753/1762), treats the cadence as the close of a *period* and insists
the performer shape it: the last note of a period is held a moment longer than written, the hand is
lifted gently, and the close is often prepared by a **sigh** (the *Seufzer*, the appoggiatura that
leans and resolves — the same figure the code uses for `sigh` at `src/director.cc:1783`). His
"soft" (galant) style ends a phrase with a *diminuendo and a pause*, not a hammering. Leopold Mozart,
*A Treatise on the Fundamental Principles of Violin Playing* (1756), makes the phrase exactly a
sentence: "the end of a phrase must be distinguished from its beginning," and the bow must be "brought
to a stop" at the close — the bow's speech ends where the sentence ends. Quantz, *On Playing the
Flute* (1752), ties the ending to the breath: a good player knows *where* to breathe, the cadence is
the place for it, and the last note of a period is held while the breath is taken. The doctrine in
all three: **the ending is prepared (a lean, a swell, a breath), given more time than written
(agogic), and released — never dropped.**

**The nineteenth and twentieth centuries — the ending as memory.** Heinrich Neuhaus, *The Art of
Piano Playing*, teaches that a phrase is a sentence with a beginning, middle and end, and that the
end must be *felt* by the player before it is heard; his "hidden pedal" and his warning against
unmotivated ritardandi both serve the ending — the close must be *earned* by the phrase's own
motion. Ivan Galamian, *Principles of Violin Playing and Teaching*, and Carl Flesch, *The Art of
Bowing*, give the string player the same rule in bow terms: the bow slows, lightens and tapers into
the close, and the last note is given the bow's remaining speed as an agogic weight. Marcel Moyse,
*Tone Development Through Interpretation*, puts it for winds and singing: phrasing is punctuation,
the phrase is a conversation, and **you never end a phrase without having said something** — the
ending must be the point of what was said, not a habit. For singers the old Italian school and
Richard Miller, *The Structure of Singing*, agree: the breath is the phrase's punctuation, and the
release of a phrase is a *sigh* or a *lift*, shaped by the same appoggiatura the Baroque used.

**Jazz — the ending of a chorus.** Jazz pedagogy treats the end of a solo like the end of a story:
it should feel *inevitable*, and it is usually made by returning to the tune's last phrase (the
"head"), by a **tag** (a short repeated figure that closes), or by a **stop chorus** (the band stops
behind the last note). The bebop tradition's endings — Charlie Parker's stepwise falls to the root,
Dizzy Gillespie's sharp cuts — are the same grammar as the classical cadence, spoken faster. The
rule: **the last chorus says the thing; the ending confirms it.**

**Outside the Western art canon.** The same four-part grammar (cadence, form, release, what follows)
appears wherever there is phrase music, with local colour:
- **Hindustani music**: the arrival on the **sam** (the cycle's first beat) is the cadence; the
  **tihai** — a figure repeated three times with equal rests so that all three land on the sam — is
  the classic *rhythmic cadence* (Wikipedia, *Tihai*: "used as a rhythmic cadence … to mark the end
  of a melody or rhythmic composition").
- **Flamenco**: the **remate** (the closing figure) and the *lloro* ("cry") end a *cante* phrase; the
  **Andalusian cadence** (i–VII–VI–V) is the descent that closes *palos* like *soleá* — though, as
  Wikipedia notes, it is an *ostinato* more often than a true one-time close.
- **Gamelan**: the phrase ends where the **gong ageng** sounds — the colotomy of the *gongan* cycle
  *is* the cadence; the last note of a *gending* always lands on the big gong.
- **Shakuhachi / Japanese aesthetics**: the ending is a release into **ma** (the meaningful
  negative space); the note's decay *is* the phrase's close, and the silence after it is not empty.
- **Bagpipe**: the bag never stops, so phrase ends are made by **grace notes** (doublings, throws)
  and by the *close* of a movement, not by stopping the air.
- **West African drumming and choral singing**: the ending is a **unison accent and a cut** — the
  lead drum's or conductor's release gesture, the whole ensemble stopping together; in isicathamiya
  the phrase ends with a **soft falling glissando** (`research/singing_african_choral.md`).

**The peak–end rule.** Kahneman's psychology (the *peak-end rule*: an experience is remembered by its
peak and its end) is the modern reason the ending matters so much: the listener's memory of a phrase
is its climax and its close. A graceful ending is not decoration — it is what makes the phrase
removable as a whole.

---

## 3. Does the ending depend on what kind of phrase it is? Yes — six ways

1. **Cadential strength.** A PAC wants a full stop: taper, agogic weight, breath, maybe a fermata.
   A half cadence wants a *lift* — the sound stops but the phrase is visibly unfinished, so the
   player leans forward into what follows. A deceptive cadence wants *no rest at all* — the surprise
   is the point, so the release is quick and the next phrase enters almost immediately (the code's
   `Elided`/`Overlapped` joins, `Phrases.md`). A plagal cadence wants a soft, settling release.
2. **Antecedent vs consequent.** In a period, the antecedent's ending must sound *open* (weaker
   cadence, less taper, a lighter breath) and the consequent's *closed* (fuller cadence, deeper
   taper, longer breath). Playing the antecedent like the consequent breaks the question-and-answer.
3. **Sentence vs period.** In a sentence (presentation–continuation–cadence) the ending is the
   cadence after the continuation, so it can be *bigger* (the continuation has built tension); in a
   period the consequent's cadence balances the antecedent, so it is *proportionate*.
4. **Register and dynamics.** A phrase ending in the high piano needs a different release (a lift or
   a let-ring, since a taper would lose the note) from one in the low forte (a taper and a breath
   carry further). The director's hairpin already arcs up to the climax and down (`src/director.cc:822`),
   so the ending's dynamics are largely set — the instrument's job is the *release*, not the level.
5. **Texture.** Monophonic phrases end on the breath (winds, singing); homophonic phrases end with
   all parts releasing together (the conductor's cut-off); polyphonic phrases end by voice leading
   (the dissonance resolving), so the release is carried by the resolving voice, not the melody.
6. **The piece's last phrase.** `kCuePhraseEnd == 2` (`src/director.cc:1886`) marks the piece's own
   end: the biggest release — the longest breath, the deepest taper, the fermata, the ritardando —
   and the code already treats it differently (`src/player.cc:829`: *the piece's own end: as
   written*).

---

## 4. The general rules of a graceful ending (instrument-independent)

From the above, the rules every instrument obeys, in the order they happen:

1. **Prepare the close.** A swell into the cadence (the Baroque "small swell into the cadence",
   `src/director.cc:810`, arc at `e-1` +0.03), or a lean on the penultimate note, or the sigh
   appoggiatura. The ending is *earned* by the phrase's own motion.
2. **Give the last note its agogic weight.** A moment longer than written (the director's
   `PJ_PHRASE_FINAL_SLOW` lengthens the last 1.5 beats by 4–8%, `src/director.cc:2722`; the rubato
   lingers on the crest and pays it back by the phrase's end, `src/director.cc:2680`). The last note
   is *said*, not played.
3. **Release, don't drop.** Taper (diminuendo), lift (hand/breath/bow raised), cut (dry stop) or
   let-ring (decay) — chosen by the instrument's physics and the phrase's kind (§3).
4. **Take the breath (or the silence) after.** The silence is part of the ending (`Phrases.md`).
   Winds and singers breathe at the director's phrase ends; the rest of the world rests.
5. **Vary a repeated ending.** A phrase said again is not said the same way twice (the director's
   `keying` varies repeated phrases, `src/director.cc:800`; the owner's rule of 2026-12-06: "the
   choice depends on the rhetorical function of the repetition").
6. **End the piece biggest.** `kCuePhraseEnd == 2`: the longest breath, the deepest taper, the
   fermata, the ritardando.

The instruments differ in *which* release their physics allows and *how* the culture shapes it. That
is the rest of this document.
---

## 5. Instrument by instrument, in General MIDI order

Each entry: what the instrument's own playing culture expects at a phrase end (the research), what
pajupilli does today (code), and what is missing. The director hands every player the same cue —
`kCuePhraseEnd` (`src/director.h:52`) — so the question for each instrument is what it *does* with
it, and what its culture says it should do.

### Piano (1–8)

**The culture.** The piano cannot taper a single note: the hammer's strike is fixed, so the ending
is made by three things the player controls — *which keys are released when* (the release of the
hand), *what the pedal does* (the damper pedal's lift or catch, the "hidden pedal" of Neuhaus), and
*the timbre* (una corda, the finger's weight). The classical ideal (C.P.E. Bach, Mozart): the last
note of a period is held a moment past its written value, the hand lifts gently, and the silence
after it is part of the phrase. The Romantic ideal: the pedal blurs the close, and the ending is the
wrist's "sigh" — a relaxed drop, not a hammering. Czerny's rule for the close: the fingers leave the
keys *with* the sound, never ahead of it. The cadenza is the piano's own free-time ending: the
orchestra stops, the soloist says the close in its own time, and the trill or turn at the end is the
cadence's signature.

**What pajupilli does.** The piano's phrase end is mostly handled above the instrument: the director's
hairpin arcs down after the climax (`src/director.cc:822`), the volume line gives a long last note a
"coming away" diminuendo in its last 45% (`src/volumeline.cc:301`, kind 2), `PJ_PHRASE_FINAL_SLOW`
lengthens the last 1.5 beats by 4–8% (`src/director.cc:2722`), and the rubato pays the crest's
linger back by the phrase's end (`src/director.cc:2680`). The instrument itself reads the cue in two
places: the hammered dulcimer's tremolo "slowing out (a cadence), its last stroke left to ring"
(`src/pianoinst.cc:1363`, `PJ_BAR_ROLL_END`), and the pedal plan, which lifts over rests and at the
end. The soft pedal (`softPedal`, `src/pianoinst.cc:1379`) and una corda exist, but nothing ties
them to a phrase end.

**Missing.** No phrase-end release of its own: the close is all level and length, no *timbre* move
(the soft pedal or a lift of weight into the last note), no "sigh" wrist into the cadence's
appoggiatura, no distinct treatment of the piece's last chord (`kCuePhraseEnd == 2`) beyond the
general lengthening. The pedal plan's end lift is the only cue-driven release; a pianist's catch
pedal or a dry close on a half cadence is not modelled.

### Chromatic percussion (9–16)

**The culture.** Struck instruments end a phrase by *what they do with the stick and the decay*.
The glockenspiel and celesta have no damper: the close is a single stroke and the bar's natural
decay, the player's hand sometimes catching the bar to shorten it. The vibraphone's close is made by
the *damper pedal* — the bar pedal lifted at a phrase's end lets the sound ring, pressed catches it;
the mallet's "let vibrate" is the player's release. The marimba's close is the classic: a *roll that
slows out* (the left hand's roll decelerating into the last stroke) or a single stroke with the hand
or finger damping the bar; xylophone, being dry, needs no damping — the stroke and the silence are
the close. Tubular bells end by the hand on the tube (the damper) or by the tube's long decay; the
strike is the cadence. The hammered dulcimer's close is its tremolo slowing out.

**What pajupilli does.** The marimba and xylophone roll at a phrase's last note, and the roll's
handling of the cue is exactly the culture's: "a phrase's last note … a short one … a single stroke
left to ring, as a player ends a phrase; a longer one rolled, the roll slowing out"
(`src/barsinst.cc:236`, `PJ_BAR_ROLL_END`). The dulcimer's tremolo does the same (`src/pianoinst.cc:1363`).
The vibraphone's damper pedal is planned (the pedal plan lifts over rests and at the end), and the
vibraphone's roll (`src/roll.h`) is shared with the bars. The celesta, glockenspiel, music box and
tubular bells get the director's level and length treatment but no instrument-level release: no hand
catching a bar, no tube damper, no mallet timbre move at the close.

**Missing.** The vibraphone's pedal is planned but not tied to the *phrase* cue specifically; the
celesta/glockenspiel/music-box/tubular-bells have no phrase-end damping or timbre move. The
music box's fixed-cylinder character (its phrase is the cylinder's, the ending the last pin's
decay) is not modelled as a phrase-end event.

### Organ (17–24)

**The culture.** The organ has no decay and no dynamic touch: a note sounds while the key is held
and stops when it is released, so the phrase end is made by *articulation* (how the key is released —
a clean lift, a lingering hold), *registration* (which stops sound, the "great amen" plagal close,
the crescendo pedal of the Cavaillé-Coll), and *the breath-like rest* between phrases. The
Baroque chorus ends a phrase with a breath in the *singers'* sense — the organist's rest is the
phrase's comma; the chorale prelude's close is the final chord held to its full value and released
cleanly. The romantic organ's close is a registration change and a pedal point. The accordion and
bandoneon, being bellows instruments, end a phrase by the *bellows*: the pump or push that carries
the air through the close, the bellows' "sob" on a tango's phrase end, the reversal that shapes the
release.

**What pajupilli does.** The organ plan (`src/organplan.cc`) works in phrases of eight bars
(`src/organplan.cc:688–711`): registrations change by phrase, the manualiter phrases a contrast, the
pedal is planned phrase by phrase. But the *key release* at a phrase end is not cue-driven: the
organ's notes are held to their written length and released, with no lift or lingering tied to
`kCuePhraseEnd`. The accordion's bellows (`src/accordion.cc`, `src/bellowstile.cc`) reverse with the
music, not with the phrase; the bellows' "give under the reeds' air" (`PJ_ACC_SAG`) and the valve
turnover at zero pressure (`src/accordion.cc:660`) are physics, not phrasing. The harmonica's close
is the one cue-driven release in this family: "the phrase's end opens the hand" (`src/harmonica.cc:957`
— the cupped hand's wah opening as the phrase ends). The bandoneon's tango sigh is not modelled as a
phrase-end event.

**Missing.** No key-release articulation at phrase ends (the organist's lift or lingering hold); no
registration move tied to the cadence (the "great amen" or a soft close); the accordion's bellows
does not shape a phrase end; the bandoneon's *arrastre*/*marcatu* close is absent. The harmonica's
hand opening is the model the rest of the family should follow.

### Guitar (25–32)

**The culture.** The guitar's phrase end is made by *what the left hand does with the string*: the
classical player's *apoio* (rest stroke) or *tirando* (free stroke) release, the hand muting the
string or letting it ring into the next chord; the flamenco player's *remate* (the closing figure)
and *rasgueado* stop, often with a sudden mute; the electric player's palm mute or the volume knob's
close, the whammy's dive, the feedback's fade. The nylon-string's close is a *sigh* of the right
hand's release; the steel-string's is a strum's catch. The harmonic's close is its long decay, cut
by the touching hand.

**What pajupilli does.** The guitar family (`src/guitarinst.cc`, `src/band.cc`'s `kBandPluck`) gets
the director's level and length treatment. The banjo's cadence is the one cue-driven hold in the
pluck family: the cadence's note is "held longer" (`src/banjoplan.cc:231–233` — `cadence ? 20 + 5*sym :
7.5 + 2.5*sym` ms of lean, the timing pushed). The flamenco guitar (`research/` and
`src/guitarinst.cc`) has its rasgueado and remate figures, but nothing ties them to `kCuePhraseEnd`.
The electric guitar's palm mute and volume close are amp physics (`src/guitaramp.cc`), not phrase
events. Guitar harmonics (`program 32`) get no special close.

**Missing.** No string-release event at a phrase end (the hand muting or the let-ring), no
palm-mute or volume-knob close tied to the cue, no flamenco remate at the cadence. The banjo's
cadence hold is the only model; the guitar family should share it.

### Bass (33–40)

**The culture.** The double bass's phrase end is the bow's: the bow slows, lightens and tapers into
the close (Galamian, Flesch), the last note given the bow's remaining speed as an agogic weight; the
solo's close may be a *lift* (the bow raised off the string) or a *pizzicato* ending. The electric
bass's close is the palm mute or the let-ring; the fretless player's close is a *slide* off the note;
the slap bass's close is the slap and the mute. The walking bass's close is the last note's release
into the turnaround.

**What pajupilli does.** The bowed bass (`src/bassinst.cc`, `src/bass.cc`) has the bow's stroke
taper: the director marks a stroke's taper at the phrase end (`src/director.cc:2939` —
`strokes[s].taper = d.cues[ln[e]].v[kCuePhraseEnd] > 0.5f`), and the taper is the stroke's weight
easing (`src/bowing.cc:21` — `if (x.taper) w += 0.3`). The bass's phrase-end release is thus partly
modelled through the bow. The electric bass (`src/ebass.cc`) and fretless (`src/fretless.cc`) get
the level/length treatment; the slap bass's mute close is not cue-driven.

**Missing.** The bowed bass's taper is there, but the *lift* (the bow raised off the string at a
phrase end) and the pizzicato ending are not; the electric/fretless/slap basses have no phrase-end
release event (no palm mute, no slide-off). The walking bass's turnaround close is not modelled.

### Strings (41–48)

**The culture.** The bowed string's phrase end is the bow's speech ending: the bow slows, lightens
and tapers into the close (Leopold Mozart: the bow "brought to a stop"; Galamian, Flesch: the taper
and the agogic weight on the last note), the vibrato widens and then *stops* before the note dies
(the *morendo*), and the last note is either *let ring* (the finger lifting, the string sounding on)
or *damped* (the finger or bow touching it silent). The solo's close may be a *lift* — the bow
raised off the string, the sound cut clean. The pizzicato's close is the pluck and the hand's mute.
The harp's close is the pedal (the damper pedal lifted to let the sound ring, or pressed to catch
it) and the hand's mute of the string; the glissando's close is its decay. The timpani's close is
the *damping hand* on the head or the *roll* slowing out; the modern pedal's release is the close.

**What pajupilli does.** The bowed strings have the most complete phrase-end machinery of any family:
the director marks the phrase end's stroke taper (`src/director.cc:2939`), the taper eases the
stroke's weight (`src/bowing.cc:21`), the bell articulation lets the phrase end *go*
(`src/director.cc:2186`, `end = c.v[kCuePhraseEnd] > 0.5f` — "phrase ends let go"), the two-note
slur's second note is tapered (`src/director.cc:2203`), and the bowed player's *release* is the
owner's own model of 2026-12-13 (`src/bassinst.cc:1560`: "cello: perhaps roll the finger a little
higher pitch when releasing string: that … pull it, its stiffness's stretch heard, the swing's going
as it dies", measured by `tools/releasedrift.py`). The harp's pedal plan lifts over rests and at the
end, and its lean is planned phrase by phrase (`src/harpinst.cc:594`, `leanOn`). The timpani's
damping hand is modelled for the timbal (`src/handdrum.cc:1066`: the damping hand's eagerness rises
"where the rest falls at a phrase's end … every fourth bar's, x1.6"), and the timpani itself
(`src/timpani.cc`) has the pedal and the roll.

**Missing.** The bowed strings' *vibrato stopping* into the close (the morendo) is not tied to the
cue; the *lift* (the bow raised off the string) is not modelled as a phrase-end event; the pizzicato
ending (the hand's mute) is not cue-driven. The harp's pedal is planned but not tied to the phrase
cue specifically. The timpani's damping at a phrase end is modelled for the timbal but not for the
timpani's own head.

### Ensemble (49–56)

**The culture.** The section strings' close is the *section's* bow: all bows taper together, the
concertmaster's bow sets the close, and the section breathes as one. The synth strings' close is the
filter's release and the reverb's tail. The choir's and the voice's close is the *breath*: the
singer's phrase ends where the breath is taken, the vibrato widens and stops (the morendo), the
release is a *sigh* or a *lift*, and the silence after is part of the phrase. The orchestra hit's
close is the conductor's *cut-off*: the hands close, the sound stops together, and the release is
the gesture's after-math.

**What pajupilli does.** The choir (`src/choir.cc`) shapes the phrase's *first* note (the breath
taken before it, `src/choir.cc:69`, `296`: tau ~147 ms at a phrase's first note, "a rest of 0.6 s or
more before it: the breath taken, the tone begun calmly"), but the phrase *end* is not cue-driven —
the choir's notes are released by their written length. The jazz singer (`src/jazzsinger.cc`) is the
most complete: it breathes at the director's phrase ends (`src/jazzsinger.cc:3215`:
`fresh = note_[i-1].phraseEnd || …`), straightens its tone more at phrase ends (`src/jazzsinger.cc:4175`:
`chance = kStraight * (n.phraseEnd ? 1.5 : 1.0)`), and pairs its vibrato at phrase ends
(`src/jazzsinger.cc:4240–4267`). The orchestra hit (`program 56`) gets the level/length treatment;
the conductor's cut-off is not modelled. The synth strings' filter release is not cue-driven.

**Missing.** The choir's phrase-end breath and morendo are absent (only the phrase-start breath is
modelled); the section strings' unified taper is not tied to the cue; the orchestra hit's cut-off is
not modelled. The jazz singer is the model the choir should follow.

### Brass (57–64)

**The culture.** The brass player's breath is the bow: the phrase ends where the breath is taken,
and the close is made by the *release of the air* — the buzz may stop clean or the note may *fall*
(the pitch dropping at the close, the jazz *doit* rising, the classical *taper*). The bell's *sway*
and *aim* shape the close: the bell is raised toward the hall as the phrase ends (the sound opening
out) or lowered (the sound closing in). The muted trumpet's close is the mute's pull. The trombone's
close is the *glissando* — the slide's fall or rise into the next phrase. The tuba's close is the
deep breath's release.

**What pajupilli does.** The brass family has the most physically modelled phrase-end behaviour
after the strings: the player's *bell aim* is lowered into a phrase's end (`src/performer.cc:337`:
`ending = cued_ && cue_.v[kCuePhraseEnd] > 0.5f`, and the bow goes out of the phrase over 0.8 s —
`down += 12 * deg * e`, the bell rising as the phrase ends), the seated brass's *sway* is stepped
with the phrase-end cue (`src/hornplayer.cc:908`, `958`: `sway_.stepSeated(…, cued_ &&
cue_.v[kCuePhraseEnd] > 0.5f, …)`), and the horn's bell aim is raised 10° into the phrase's end
(`src/hornplayer.cc:925`: `if (cued_ && cue_.v[kCuePhraseEnd] > 0.5f) to += 10 * deg * min(1.0,
sinceOn_ / 0.8)`). The saxophone's *fall* at a phrase end is modelled for reeds (`src/reedplayer.cc:592`,
see below), and the brass's release is the air's stop (`src/brass.cc`).

**Missing.** The brass *fall* (the pitch dropping at the close, the jazz doit/fall) is not modelled
for brass (it is for reeds); the *glissando* close (the trombone's slide) is not tied to the cue;
the muted trumpet's mute-pull at a phrase end is not modelled. The bell aim and sway are the model
the rest should follow.

### Reed (65–72)

**The culture.** The reed player's phrase end is the breath's end: the air stops where the phrase
ends, the vibrato widens and stops (the morendo), and the close is often a *sigh* (the appoggiatura
that leans and resolves) or a *fall* (the jazz sax's pitch drop, the blues singer's fall-off). The
classical reed's close is a *taper* and a *breath*; the Baroque reed's close carries the *cadential
trill*; the jazz reed's close is the *fall*, the *shake*, the *sub-tone*, the *growl*. The oboe's
close is the *sigh* and the *double* (the quick double-tongue at the close); the bassoon's is the
*staccato* release; the clarinet's is the *glissando* and the *challenge* passagework's cut.

**What pajupilli does.** The reed family (`src/reedplayer.cc`) has the jazz sax's *fall* at a phrase
end: "Jazz/blues saxophone phrase-end fall (PJ_SAX_FALL=1 …): smoothly drops pitch ~3–4 semitones
over 120 ms on release" (`src/reedplayer.cc:586–592`, forced at phrase ends in jazz/pop/amped
pieces), and the duduk's *sob*: "Armenian duduk expressive falling sob on phrase-end releases"
(`src/reedplayer.cc:594–597`). The reed's *aim* (the new phrase after a breath or phrase end) is
modelled (`src/reedplayer.cc:336`: `aimEnd_ = cued_ && cue_.v[kCuePhraseEnd] > 0.5f`). The
clarinet's and oboe's cadential trill is in `Ornaments.md`/`Trills.md`; the director's sigh
appoggiatura (`src/director.cc:1783`) serves the reed's close.

**Missing.** The reed's *vibrato stopping* into the close (the morendo) is not tied to the cue; the
classical reed's *taper* is handled by the volume line but not by the reed's own release; the
bassoon's staccato close and the clarinet's glissando close are not cue-driven. The sax's fall and
the duduk's sob are the model the rest should follow.

### Pipe (73–80)

**The culture.** The flute's phrase end is the breath's end: the air stops where the phrase ends,
the close is a *taper* (the diminuendo al close) and an *airy* release (the breath's edge growing as
the note dies), and the Baroque close carries the *cadential trill* or the *shake*. Quantz and
Mozart's flute treatise: the player knows *where* to breathe, the cadence is the place for it, and
the last note is held while the breath is taken. The recorder's close is the same breath, with the
recorder's *last* note often the phrase's only silence. The pan flute's close is the *breath's*
release into the pipe's decay. The shakuhachi's close is the release into *ma*: the note's decay is
the phrase's close, the silence after it is not empty, and the *muraiki* (the breath's rush) shapes
the close. The whistle's and ocarina's closes are the breath's release. The bottle's close is the
breath's *gliss*.

**What pajupilli does.** The flute family (`src/player.cc`) has the most complete phrase-end
machinery of the winds: the pipes' last note grows "the softer, airier breath" over ~0.15 s and goes
in 50 ms (`src/player.cc:930`: `endSoft_` from `kCuePhraseEnd`, `endAir_` growing in), the pan
flute's last note is softened (`src/player.cc:89`: `kPanEndDyn_ = knob("PJ_PAN_ENDDYN", 0.12)` — "a
phrase's last note: this much softer"), the aim ends at the phrase end (`src/player.cc:235`:
`aimEnd_`), and the piece's own end is left "as written" (`src/player.cc:829`). The shakuhachi's
*muraiki* and the breath's shaping are modelled (`src/player.cc:1036`). The pan flute's roll at a
phrase's last note slows out and its last stroke is left to ring (`src/modalinst.cc:2802`,
`PJ_BAR_ROLL_END`). The recorder's phrase ends are at the director's `kCuePhraseEnd` with nothing
held over (`src/recorders.h`).

**Missing.** The Baroque flute's *cadential trill* at the close is not tied to the phrase cue (it is
in `Ornaments.md` but not phrase-end driven); the recorder's *last* note silence is not modelled as a
phrase-end event; the shakuhachi's *ma* (the silence after the note as part of the phrase) is not
modelled as a phrase-end event — the note simply ends. The flute's airy breath is the model the rest
should follow.

### Synth lead (81–88)

**The culture.** The synth lead's phrase end is the *filter envelope's release* and the *amp
envelope's release*: the sound's close is set by the release time, and the player shapes the close
with the *portamento* (the glide into the next phrase), the *LFO* (the vibrato's stop), and the
*unison's* detune. The close is often a *fall* (the pitch dropping, the lead's "sigh") or a *lift*
(the filter closing).

**What pajupilli does.** The synth lead (`src/fmsynth.cc`, `src/synth.cc`) gets the director's level
and length treatment; the envelope's release is a fixed parameter, not tied to `kCuePhraseEnd`. The
portamento and the LFO are not phrase-end driven.

**Missing.** No phrase-end release event: the envelope's release is not shaped by the cue, the
portamento does not glide into the next phrase at the cadence, the LFO does not stop at the close.
The synth lead should follow the reed's fall or the string's taper model.

### Synth pad (89–96)

**The culture.** The synth pad's phrase end is the *filter's release* and the *reverb's tail*: the
pad's close is a long decay, and the player shapes it with the *crossfade* and the *reverb's*
release. The pad's phrase end is often a *let-ring* — the sound released to decay into the next
phrase.

**What pajupilli does.** The synth pad (`src/synth.cc`, `src/padchoir.cc`) gets the director's level
and length treatment; the envelope's release and the reverb's tail are fixed parameters, not tied to
`kCuePhraseEnd`. The crossfade is not phrase-end driven.

**Missing.** No phrase-end release event: the envelope's release is not shaped by the cue, the
crossfade does not land on the cadence, the reverb's tail is not tied to the phrase's close. The
synth pad should follow the let-ring model.

### Synth effects (97–104)

**The culture.** The synth effects' phrase end is the *effect's decay*: the rain's, the soundtrack's,
the crystal's, the atmosphere's, the brightness's, the goblins', the echoes', the sci-fi's close is
the effect's natural decay, and the player shapes it with the *pan* and the *reverb's* release. The
effect's phrase end is often a *let-ring* — the effect released to decay into the next phrase.

**What pajupilli does.** The synth effects (`src/synth.cc`, `src/effects.cc`) get the director's
level and length treatment; the effect's decay is a fixed parameter, not tied to `kCuePhraseEnd`.
The pan and the reverb's release are not phrase-end driven.

**Missing.** No phrase-end release event: the effect's decay is not shaped by the cue, the pan does
not move at the cadence, the reverb's tail is not tied to the phrase's close. The synth effects
should follow the let-ring model.

### Ethnic (105–112)

**The culture.** Each ethnic instrument's phrase end is its own culture's:
- **Sitar (105)**: the close is the *meend* (the glide) and the *gamaka* (the vibrato) at the
  ending, the arrival on the *sam* (the cycle's first beat), the *tihai* (the rhythmic cadence
  repeated three times landing on the sam), the *rela*'s release. The tanpura's drone never stops, so
  the close is made by the string's release and the drone's continuity.
- **Banjo (106)**: the close is the *roll* slowing out, the *clawhammer*'s drop-thumb and mute, the
  *up-pick*'s release. The banjo's cadence is held longer (`src/banjoplan.cc:231–233`).
- **Shamisen (107)**: the close is the *suri* (the bend) and the *stop* (the hand muting the
  string), the *sawari* (the buzz), the *honshi*'s release.
- **Koto (108)**: the close is the string's *decay* (the koto rings and decays), the *push* (the
  *oshi* at the ending), the hand's mute.
- **Kalimba (109)**: the close is the tine's *release* (the thumb muting the tine), the *decay*, the
  mbira's *buzz*.
- **Bagpipe (110)**: the bag never stops, so the close is made by *grace notes* (the doublings, the
  throws) and by the *close* of a movement, not by stopping the air. The piobaireachd's close is the
  *ca* and the *crunluath*.
- **Fiddle (111)**: the close is the bow's *taper*, *lift*, *chop*; the old-time fiddle's close is
  the bow's *dig* and *release*; the Irish fiddle's close is the *cut* and the *roll*; the
  bluegrass fiddle's close is the *break* and the *tag*.
- **Shehnai (112)**: the close is the breath's release, the *meend* and the *gamaka*, the Indian
  shehnai's *tidan*'s arrival.

**What pajupilli does.** The ethnic family (`src/band.cc`, `src/designs.cc`) gets the director's
level and length treatment. The banjo's cadence hold is the one cue-driven event (`src/banjoplan.cc:231–233`
— the cadence's note held longer). The sitar, shamisen, koto, kalimba, bagpipe and shehnai have no
phrase-end release event. The fiddle's bow taper is handled by the director's stroke taper
(`src/director.cc:2939`) as for the other bowed strings.

**Missing.** No phrase-end release for the sitar's *meend*/*gamaka*, the shamisen's *suri*/*stop*,
the koto's *decay*/*push*, the kalimba's *tine release*, the bagpipe's *grace notes*, the shehnai's
*meend*. The banjo's cadence hold is the only model; the rest of the family should follow it.

### Percussive (113–120)

**The culture.** The percussive instruments' phrase end is the *strike's release*: the tinkle bell's
close is its decay; the agogo's is the *accelerando* into the close; the steel drum's is the
*improvisation's* ending (the steel band's *riff* and the *stop*, the *bass pan*'s close, the
*sent-down*); the woodblock's is the *strike* and the *hand mute*; the taiko's is the *kuchi shiri*
and the *stop* (the *kiai* and the *stop*, the *bachi*'s release by the hand); the melodic tom's is
the *roll* and the *stop*; the synth drum's is the *envelope's release*; the reverse cymbal's is the
*swell into* the next phrase (the reverse cymbal used as a *fill into* the ending).

**What pajupilli does.** The percussive family (`src/drumkit.cc`, `src/drummachine.cc`,
`src/timpani.cc`, `src/handdrum.cc`) gets the director's level and length treatment. The drum kit's
phrase-end fills are modelled (`src/drumkit.cc:519`: the end score `e%8` for section ends, `e%4` for
phrase ends, the fill's placement). The timpani's damping hand is modelled for the timbal
(`src/handdrum.cc:1066`) but not for the timpani's own head. The steel drum's and taiko's closes are
not cue-driven.

**Missing.** No phrase-end release for the tinkle bell, agogo, steel drum, woodblock, taiko, melodic
tom, synth drum, reverse cymbal. The drum kit's fill placement is the model; the rest should follow
it.

### Sound effects (121–128)

**The culture.** The sound effects' phrase end is the *effect's decay*: the fret noise's, the breath
noise's, the seashore's, the bird tweet's, the telephone's, the helicopter's, the applause's, the
gunshot's close is the effect's natural decay, and the player shapes it with the *pan* and the
*reverb's* release. The effect's phrase end is often a *let-ring* — the effect released to decay into
the next phrase. The applause's close is the *ovation* at the end of a piece; the gunshot's close is
the *echo*.

**What pajupilli does.** The sound effects (`src/effects.cc`, `src/synth.cc`) get the director's
level and length treatment; the effect's decay is a fixed parameter, not tied to `kCuePhraseEnd`.
The pan and the reverb's release are not phrase-end driven.

**Missing.** No phrase-end release event: the effect's decay is not shaped by the cue, the pan does
not move at the cadence, the reverb's tail is not tied to the phrase's close. The sound effects
should follow the let-ring model.

---

## 6. The non-GM variants

The project's own instruments beyond General MIDI. Each is listed with its phrase-end behaviour and
what its own culture expects.

**Clarinets (clarinet-a, oehler-clarinet, classical-clarinet, eb-clarinet, bass-clarinet).** The
Oehler and classical clarinets are the Baroque/Classical instruments: their phrase ends carry the
*cadential trill* and the *sigh* appoggiatura, and the classical close is a *taper* and a *breath*.
The bass clarinet's close is the deep breath's release. Today: the reed family's machinery
(`src/reedplayer.cc`), the director's sigh appoggiatura (`src/director.cc:1783`); the cadential trill
is in `Ornaments.md` but not phrase-end driven. *Missing:* the cadential trill at the close, the
classical taper tied to the reed's own release.

**Duduk.** The Armenian duduk's phrase end is the *falling sob* — already modelled
(`src/reedplayer.cc:594–597`, `PJ_DUDUK_EXPRESS`: "Armenian duduk expressive falling sob on
phrase-end releases", 85 ms, sinceOn ≥ 0.38). This is the most complete phrase-end release in the
project. *Nothing missing.*

**Shawm.** The Baroque shawm's phrase end carries the *cadential trill* and the *breath*; the close
is a *taper* and a *lift*. Today: the reed family's machinery; no phrase-end trill. *Missing:* the
cadential trill at the close.

**Recorders (soprano/alto/tenor/bass recorder).** The recorder's phrase end is the breath's end with
nothing held over (`src/recorders.h`: phrase ends at the director's `kCuePhraseEnd` with nothing held
over, or a silence of `PJ_RECORDER_BREATH` 0.4 s); the *last* note of a phrase is often the phrase's
only silence. Today: the recorder family's machinery. *Missing:* the *last* note silence as a
phrase-end event (the note simply ends).

**Wiener oboe / baroque oboe.** The Baroque oboe's phrase end carries the *cadential trill* and the
*sigh*; the close is a *taper* and a *breath*. Today: the reed family's machinery, the director's
sigh. *Missing:* the cadential trill at the close.

**French bassoon / contrabassoon.** The bassoon's phrase end is the *staccato* release and the
*sigh*; the contrabassoon's is the deep breath's release. Today: the reed family's machinery.
*Missing:* the staccato close tied to the cue.

**Rotary trumpet / double horn / wiener horn / german trombone / f tuba.** The Vienna horns' phrase
end is the *sway* and the *bell aim* (already modelled, `src/hornplayer.cc:908,925,958`); the german
trombone's close is the *glissando*; the f tuba's is the deep breath's release. Today: the brass
family's bell aim and sway. *Missing:* the trombone's glissando close tied to the cue.

**Lead voices (lead-voice, lead-fusion, lead-fusion-hot).** The lead voice's phrase end is the
*portamento* into the next phrase and the *fall*; the fusion leads' close is the *filter's release*.
Today: the synth lead's machinery. *Missing:* the portamento at the cadence, the fall at the close.

**Synth bass variants (synth-bass-1/2, acid-bass).** The synth bass's phrase end is the *filter's
release* and the *envelope's release*; the acid bass's close is the *filter's sweep* into the next
phrase. Today: the synth bass's machinery. *Missing:* the filter sweep at the cadence.

**Melodic tom circuit.** The melodic tom's phrase end is the *roll* and the *stop*. Today: the
percussive family's machinery. *Missing:* the roll slowing out at the close (as for the marimba).

**Pad choir.** The pad choir's phrase end is the *crossfade* and the *reverb's tail*. Today: the
synth pad's machinery. *Missing:* the crossfade landing on the cadence.

**Classical viola.** The classical viola's phrase end is the bow's *taper* and the *sigh*; the close
is a *lift* or a *let-ring*. Today: the bowed strings' machinery (`src/bassinst.cc`, the director's
stroke taper). *Missing:* the *lift* and the *let-ring* as phrase-end events.

**Kontra fiddle / fiddle waveguide.** The fiddle's phrase end is the bow's *taper*, *lift*, *chop*;
the old-time close is the bow's *dig* and *release*; the Irish close is the *cut* and the *roll*.
Today: the bowed strings' machinery. *Missing:* the *chop* and the *cut* as phrase-end events.

**Upright piano.** The upright's phrase end is the *soft pedal* (the una corda's closer) and the
*damper's* release; the close is the hand's lift. Today: the piano family's machinery, the soft
pedal (`src/pianoinst.cc:1379`), the dulcimer's tremolo slowing out (`src/pianoinst.cc:1363`).
*Missing:* the soft pedal tied to the phrase cue; the hand's lift as a phrase-end event.

**Electric piano reed.** The electric piano's phrase end is the *tone wheel's* decay and the *damper's*
release; the close is the hand's lift. Today: the piano family's machinery. *Missing:* the tone
wheel's decay tied to the cue.

**Clavi late / clavi early.** The harpsichord's and clavi's phrase end is the *registration* change
(the stops change between phrases, `src/harpsichord.cc:413,430`) and the *mute* (the slider part of
the way in at a thin quiet phrase, `src/clavi.cc:690`). Today: the registration plan by phrase.
*Nothing missing for the registration; the mute is phrase-start driven, not phrase-end.*

**Drum variants (brush-snare … concert-snare).** The drum kit's phrase-end fills are modelled
(`src/drumkit.cc:519`: the end score `e%8` for section ends, `e%4` for phrase ends). The brush
snare's close is the *brush's sweep*; the concert snare's is the *rimshot*. Today: the drum kit's
machinery. *Missing:* the brush's sweep and the rimshot tied to the cue.

**Flamenco guitar / slide guitar.** The flamenco guitar's phrase end is the *remate* (the closing
figure) and the *rasgueado*'s stop with a sudden mute; the slide guitar's close is the *slide* off
the note. Today: the guitar family's machinery. *Missing:* the remate and the slide-off tied to the
cue.

**Harpsichord variants (harpsichord-8/full, gedackt-8, rohrgedackt-8, principal-8).** The
harpsichord's phrase end is the *registration* change (the stops change between phrases,
`src/harpsichord.cc:413,430`) and the *lute stop's* release; the close is the hand's lift. Today:
the registration plan by phrase. *Nothing missing for the registration.*

**Organ variants (organ, organ-crescendo, organ-88, tonewheel variants).** The organ's phrase end is
the *registration* change and the *crescendo pedal's* swell; the close is the key's release. Today:
the organ plan's phrase-based registration (`src/organplan.cc:688–711`). *Missing:* the key release
articulation at the close; the crescendo pedal tied to the cadence.

**Blues harmonica.** The blues harmonica's phrase end is the *hand vibrato* and the *bend*; the close
is the hand's release. Today: the harmonica's hand opening at the phrase end (`src/harmonica.cc:957`).
*Nothing missing.*

**Vibraphone-25r.** The vibraphone's phrase end is the *damper pedal* (lifted to let the sound ring,
pressed to catch it) and the *mallet's* release. Today: the vibraphone's pedal plan, the roll
(`src/roll.h`). *Missing:* the pedal tied to the phrase cue specifically.

**Mbira.** The mbira's phrase end is the *tine's release* (the thumb muting the tine) and the *buzz*;
the close is the hand's release. Today: the kalimba family's machinery. *Missing:* the tine release
tied to the cue.

---

## 7. Gaps and priorities

The instruments with the most complete phrase-end machinery are the **bowed strings** (the director's
stroke taper, the bell articulation's "phrase ends let go", the two-note slur taper, the owner's
release-drift model of 2026-12-13), the **brass** (the bell aim and sway into the phrase's end), the
**flute family** (the airy breath at the last note, the pan's softening, the shakuhachi's breath),
the **jazz singer** (the breath, the straightening, the vibrato pairs at phrase ends), the **reed
family** (the sax's fall, the duduk's sob), and the **banjo** (the cadence hold). These are the
models the rest should follow.

The gaps, in the order they matter:

1. **The choir's phrase-end breath and morendo.** The choir shapes the phrase's *first* note (the
   breath taken before it) but not its *end*; the jazz singer already does both. The choir should
   follow the jazz singer.
2. **The organ's key-release articulation.** The organ has no decay, so the phrase end is the key's
   release — a lift or a lingering hold — and the registration's move at the cadence. Neither is
   cue-driven today.
3. **The guitar family's string release.** The hand muting or letting the string ring at the phrase
   end, the palm mute, the flamenco remate. The banjo's cadence hold is the model.
4. **The electric/fretless/slap basses' close.** The palm mute, the slide-off, the slap's mute.
5. **The reed family's vibrato stopping (the morendo).** The sax's fall and the duduk's sob are
   there, but the vibrato's stop into the close is not tied to the cue.
6. **The brass *fall* and the trombone's glissando.** The jazz doit/fall is modelled for reeds but
   not for brass; the trombone's slide close is not cue-driven.
7. **The ethnic family's closes.** The sitar's *meend*/*gamaka*, the shamisen's *suri*/*stop*, the
   koto's *decay*/*push*, the kalimba's *tine release*, the bagpipe's *grace notes*, the shehnai's
   *meend*. The banjo's cadence hold is the model.
8. **The percussive family's closes.** The tinkle bell, agogo, steel drum, woodblock, taiko, melodic
   tom, synth drum, reverse cymbal. The drum kit's fill placement is the model.
9. **The synth family's envelope release.** The filter's and amp's release are not shaped by the cue;
   the portamento does not glide into the next phrase at the cadence.
10. **The piece's last phrase (`kCuePhraseEnd == 2`).** The code treats it "as written"
    (`src/player.cc:829`), but the biggest release — the longest breath, the deepest taper, the
    fermata, the ritardando — is not systematically the biggest.

---

## 8. References

**The project's own documents.** `Phrases.md` (the joins between phrases), `Phrasing.md` (velocity as
information, the per-instrument status table), `Breathing.md`, `Hairpins.md`, `VolumeLines.md`,
`Ornaments.md`, `Trills.md`, `Pedaling.md`, `StrokePlacement.md`.

**The project's research notes.** `research/bow_landing.md` (the phrase's last note, the two-note
slur's taper, the `PJ_BELL_*` knobs), `research/singing_african_choral.md` (isicathamiya's soft
falling glissando off phrase ends), `research/singing_blues_gospel_soul.md` (the blues singer's
phrase-end falls, the vibrato on the last note), `research/slurs.md`, `research/cello_styles.md`,
`research/jazz_guitar.md`, `research/koto_expressive.md`, `research/pedaling.md`,
`research/playing_techniques.md`, `research/stroke_placement.md`, `research/singing_chinese.md`,
`research/singing_latin_america.md`, `research/brush_stick_director.md`, `research/cymbal_plan.md`,
`research/brass_section.md`, `research/harmonica.md`, `research/jazz_drums.md`,
`research/distortion_guitar.md`, `research/panflute.md`.

**The web sources consulted.** Wikipedia: *Musical phrasing*, *Cadence (music)*, *Phrase (music)*,
*Conclusion (music)*, *Rubato*, *Fermata*, *Andalusian cadence*, *Cadenza*, *Shakuhachi*, *Tihai*,
*Gamelan*, *Flamenco guitar*, *Peak–end rule* (Kahneman). The treatises and pedagogues cited in §2
are attributed to the schools and works they come from; where a line is a paraphrase of a
well-known teaching rather than a quotation, it is marked as such.
