# PhrasingStart.md — beginning a phrase gracefully, lens by lens and instrument by instrument

*How each of pajupilli's instruments should begin a phrase, what its culture expects of the first note,
how the beginning changes with the style, the form, the meter, the register, the microtiming, and whether
the player is alone — and how the code does it today, with the gaps named. A companion to `Phrases.md`
(the joins), `Phrasing.md` (the body of a phrase) and `PhrasingEnd.md` (the last note); where this one
asks what the first note does, those ask what lies between and what the last note lets go of. The
phrasing-end document is the release; this is the entry — the opposite hand of the same gesture.*

The grammar of a beginning has three parts, and the code touches each in a different place:

- **The preparation before the sound** — the breath, the aim, the bow set on the string, the embouchure
  formed, the lift into the anacrusis. In the code this is the free-time caesura and the wind player's
  re-posing (`HeldAim::newPhrase`, `src/heldaim.h:50`), the choir's breath before the entry
  (`src/choir.cc:69,296`), and the director's plan for where a phrase may breathe (`src/breathplan.cc`).
- **The attack of the first note** — how the sound is entered: struck, breathed, bowed, tongue'd, scooped,
  aspirated, or let to fall into place. This is `kCueAccent` (`src/director.cc:1654`) and the singer's
  `onset` lever (`singer/deliveries.table`), the only place the code models the *kind* of entry.
- **The first note's place in the meter** — whether it falls on the downbeat, leans in as an anacrusis, or
  begins mid-bar (the gavotte's half-bar start). This is `weight(tick)` (`src/director.cc:975-995`) and
  the dance detection (`src/director.cc:885-894`).

The rest of this document is the divergence of lenses on those three parts: what changes the beginning when
the style changes, when the form changes, when the meter changes, when the first note sits low or high, when
the phrase carries the piece's climax, when the microtiming leans early or late, and when the player is a
soloist rather than one of fifty.

## 1. What it means to begin a phrase

A phrase's first note is its thesis. Where the last note is a release (PhrasingEnd.md), the first note is an
entry — a declaration of the phrase's character, register, and direction. The eighteenth-century treatises
were unanimous that the beginning is where the affect is established: Mattheson's *Der vollkommene
Capellmeister* (1739) holds that a piece moves in one affect, and that affect is set at the first note;
C.P.E. Bach's *Essay* (1753) insists the player "must know what he wants to say before the first note sounds"
(paraphrase — the beginning is an act of intention, not a reflex). A beginning that does not declare its
character leaves the phrase without a self.

Three conventions govern the entry, and a graceful beginning observes all three:

- **Prepare.** The sound is preceded by its preparation: a breath (wind, voice, bowed strings' bow set), a
  lift (the anacrusis), a pose (the wind player's aim, the horn player's bell). The preparation is not silence
  but the *promise* of the sound — Quantz (1752) wants the flute's first note taken with a calm, even breath,
  never gasped; Leopold Mozart (1756) wants the upbeat played lightly so the downbeat's weight is felt by
  contrast. A beginning that arrives without preparation arrives without grace.
- **Attack with the right weight.** The first note's accent is set by its position: the downbeat carries the
  weight, the upbeat leans into it, the mid-bar start (the gavotte) carries a half weight. The code's
  `weight(tick)` (director.cc:975-995) is exactly this: downbeat 1.0, the gavotte's half-bar 0.8, the
  sarabande's second beat 0.75, other beats 0.35, weak 0.0. An accent on the wrong beat inverts the meter
  (the director's own warning, `src/director.cc:3266`: treating a backbeat like a heavy downbeat "inverts
  the meter").
- **Place the first note in the contour.** The first note is the phrase's starting point; where it sits in
  the instrument's range, and whether the phrase rises from it or falls from it, is the phrase's shape. A
  phrase beginning low and climbing to its climax is a different gesture from one beginning at the climax
  and descending. The director's climax (the melody's highest note, `src/director.cc:697-720`) is the
  phrase's goal; the first note is where the climb begins.

The beginning is also where the phrase joins what came before (`Phrases.md`): an elided join lands its first
note in the middle of the breath, a fused join gives no breath at all, and a fresh join (after a long rest)
gives the full preparation. The kind of join dictates how much preparation the first note may take — a phrase
that elides cannot afford a breath, and its first note must be entered without one.

## 2. What the big masters say about phrase beginnings

The doctrine of the beginning, gathered from the treatises and the performers, with the project's own notes
where they speak to it:

- **C.P.E. Bach, *Essay on the True Art of Playing Keyboard Instruments* (1753).** The beginning is an act of
  intention: the player must know the phrase's character before the first note, and the first note must carry
  that character. The sigh (the *Seufzer*, a note leaning to the next) may fall at the beginning, but more
  often the beginning is straight — the affect is declared, not yet mourned. (Paraphrase of the Essay's
  chapters on phrase and expression.)
- **Leopold Mozart, *A Treatise on the Violin* (1756).** The upbeat is played lightly and the downbeat with
  weight, so the meter is felt by contrast; the beginning of a phrase must be "distinguished" from the notes
  that follow it. The anacrusis is a springboard, not a note of equal weight.
- **Quantz, *On Playing the Flute* (1752).** The first note is taken with a calm, even breath; the wind
  player's beginning must not be gasped. The overblown note's beginning is the hardest, because the embouchure
  must be set before the sound — the code's `HeldAim::newPhrase` (heldaim.h:50) is this pose, re-drawn at
  each phrase.
- **Mattheson (1739), *Der vollkommene Capellmeister*.** One affect per piece, set at the first note; the
  beginning declares the affect. The doctrine of the affections makes the first note the phrase's
  signature.
- **Schoenberg, *Fundamentals of Musical Composition*.** The *Grundgestalt* (basic shape) is stated at the
  beginning and developed throughout; the first motive contains the whole. The beginning is therefore not a
  beginning but a seed — everything the phrase becomes is latent in its first notes. (This is the modern
  reading of the baroque doctrine; the code's `runGoal` and the run's goal accent, director.cc:1646, gesture
  at it.)
- **The French overture (Lully, 1650s).** The slow, dotted first section begins with a heavy, sustained
  downbeat and a half-cadence that "requires an answering structure" (Wikipedia, *French overture*): the
  beginning is a statement that demands its reply. The dotted rhythm of the overture's first notes is the
  style's signature beginning.
- **The Mannheim rocket and the "Mannheim sigh."** The classical era's beginnings: the rocket (a rising
  arpeggio from the bottom) and the sigh (a leaning semitone) are both beginnings that declare the phrase's
  direction in its first gesture.
- **Wagner, *Tristan und Isolde* (1865).** The Tristan chord (F–B–D♯–G♯) begins the opera unresolved, and
  resolves only at the end of the last act (Wikipedia, *Tristan chord*): the beginning withholds the
  resolution the phrase will spend the whole work earning. The modern beginning can be an open question.
- **Stravinsky, *The Rite of Spring* (1913).** The famous opening — a high, unsettled bassoon note, arhythmic,
  without a downbeat to lean on — is the modern beginning: no meter, no resolution, a phrase that begins
  without a floor. (The code's free-time and the odd-meter lenses cover this kind of beginning.)
- **The blues and jazz onset.** The blue note and the scoop: a phrase's first note is often begun below its
  pitch and bent up (the singer's `scoop` lever, `singer/deliveries.table`: "a weighted syllable begins under
  its note, × its weight — bluesy, soulful, sultry"). The blues beginning is a bend, not a strike.
- **Hindustani alaap and Arabic taqsim.** In both, the phrase (or the piece) begins by stating the mode in
  free rhythm, from the lower register, without meter: the beginning is an exposition, not an attack. The
  taqsim states the maqam note by note; the alaap unfolds from the lower tetrachord. Neither begins on a beat.
- **Japanese honkyoku and Chinese guqin.** The shakuhachi piece begins with a single tone that settles into
  *ma* (the space between); the guqin begins with open strings and slow slides. The beginning is a settling,
  not a declaration. (The code's shakuhachi *muraiki* and the breath-before-entry lenses touch this.)
- **The peak–end rule's inverse (Kahneman).** If the ending is remembered most, the beginning anchors the
  expectation: the first note tells the listener what kind of phrase is coming, and the phrase is heard
  against that expectation. A beginning that misannounces the phrase (a heavy start to a light phrase) is
  heard as wrong even if every later note is right.
- **The owner's own note on the gavotte (Phrasing.md 2.4, cited there):** the gavotte begins its phrases from
  the half bar, so the first note is not on the downbeat — a mid-bar beginning that the code's dance detection
  (director.cc:891) weights at 0.8, nearly a downbeat.

## 3. The divergence of lenses

A phrase's beginning is not one thing but the product of many independent choices, and each choice is a
lens. The same first note is a different gesture under each lens, and a graceful beginning is the one that
satisfies all of them at once. This section walks the nine lenses the code and the repertoire between them
give us: style, form, vibrato, position in the bar, meter, register, the climactic phrase, microtiming, and
solo versus ensemble. The instrument-by-instrument review (§4) then applies these lenses to each instrument.

### Lens 1 — Style and era

The style sets the default beginning: how much preparation, how heavy the attack, how much vibrato, how
strict the meter. The director's `era` (Baroque / Classical / Romantic, `src/director.cc:1499`) and the
dance detection (`src/director.cc:885-894`) are the code's three styles; the rest of the world's styles are
named here and mostly absent from the code (a gap, §6).

| Style | The beginning it expects | In the code |
|---|---|---|
| **Baroque** | The affect declared at the first note; the dotted, heavy overture start or the light dance start; little vibrato (the note is straight, vibrato earned later); the breath taken calmly (Quantz). Doctrine: Mattheson, C.P.E. Bach, L. Mozart, Quantz. | `era == kBaroque`: vibrato delay 0.35 s, depth 0.6 (director.cc:1899-1902); dance weights (975-995); `PJ_BAROQUE_BOW` (571). |
| **Classical** | The elegant, balanced start; the Mannheim rocket or sigh; the upbeat light, the downbeat weighted; the period's antecedent begins cleanly so the consequent's reply is felt. | `era == kClassical`: vibrato delay 0.12 s, depth 0.3; the period/antecedent logic is in the phrase segmentation (595-690). |
| **Romantic** | The expressive, wide start; the note may lean (the sigh) or scoop; vibrato early and deep; the beginning may be a held, breathing-in slow chord (the nocturne) or a virtuosic rocket. | `era == kRomantic`: vibrato delay 0.12 s, depth up to 1.0; the rubato's phrase-final slow (2722) shapes the whole arc. |
| **Modern** | The unsettled, arhythmic start (the Rite's bassoon); no downbeat to lean on; the phrase may begin unresolved (the Tristan chord) and resolve later; free time. | `gFreeTime` (75-79), "a soloist's time" (571); the odd-meter gap (§Lens 5). |
| **Folk** | The tune begins where the dance begins: the reel in 6/8 on the downbeat, the hornpipe with its dotted lilt; the beginning is functional, leading the dancer; little vibrato, a clean attack. | The dance detection (885-894) covers the baroque dances; the folk tunes (reel, hornpipe) are not in the code's dance set — a gap. |
| **Blues** | The blue note: the first note bent up from below (the scoop); the beginning is a bend, not a strike; laid-back (behind the beat). | The singer's `scoop` lever (deliveries.table); `laid_back` lag +40 ms; the blues delivery (bluesy, soulful). |
| **Bluegrass** | The break begins on the downbeat, driven; the beginning is struck, not breathed; the mandolin's chop and the banjo's roll set the entry; forward, ahead of the beat. | The banjo's cadence hold (banjoplan.cc:231-233) is an ending; the bluegrass *beginning* (the drive) is not modelled — a gap. |
| **Arabic (maqam / taqsim)** | The mode stated note by note in free rhythm, from the lower register, no meter; the beginning is an exposition (the taqsim), a microtonal bending of each note (the maqam's semitones). | Not in the code; the maqam's microtones and the taqsim's free rhythm are absent — a gap (§6). |
| **Chinese (guqin / qin)** | Open strings and slow slides; the beginning settles into the tone; the *san* (free, unmetered) prelude before the *ban* (metered) body; the breath is part of the tone. | Not in the code — a gap. |
| **Japanese (honkyoku / shakuhachi)** | A single tone settling into *ma*; the beginning is a settling, the breath and the tone one gesture; the piece begins with the breath, not the note. | The shakuhachi's *muraiki* (player.cc:1036) and the wind's breath-before-entry touch this; the *ma* doctrine is not. |
| **Latin (clave / son / rumba)** | The beginning is the clave: the 3-2 or 2-3 pattern *is* the entry, and the phrase begins on a clave note, not a bar line; the montuno's beginning is the tumbao's. | The clave is not in the code; the latin delivery (if any) is not — a gap. |
| **French (overture / courante)** | The dotted, heavy overture start (Lully); the courante's even, running beginning; the French overture's first note is a sustained, weighted downbeat. | The dance detection has the sarabande, minuet, gavotte, bourrée, gigue — the courante is absent; the overture's dotted start is the gigue's lilt, close but not the same. |
| **Nordic (polska / norman hook / Swedish fiddle)** | The polska's lilt (a beginning that leans and lifts), the norman hook's drone-grounded start; the beginning is dance-functional, the fiddle's beginning leading the figure. | Not in the code — a gap (the nordic dance set is absent). |
| **Other ethnic** | Each tradition has its own entry: the bagpipe's taorluath (the grace that *is* the beginning), the gamelan's gong-grounded start, the West African cut, the flamenco *remate*'s beginning. | The bagpipe's drones (designs.cc:1757) and the gamelan gong (research notes) are partial; the entries are not modelled. |

The lens's rule: **the style sets the default beginning, and the other lenses modify it.** A Baroque gavotte
begins light from the half bar; a Romantic nocturne begins with a held, breathing-in chord; a blues begins
with a scoop; a taqsim begins in free rhythm from the low register. The code today honours the three eras and
the five baroque dances; the rest of the styles are named but not implemented.

### Lens 2 — Form and genre

The form sets what the beginning must *do*: a ballad's first note sets a scene, a dance's first note sets the
step, a nocturne's first note sets a mood, an étude's first note sets the figure. The director's phrase
segmentation (595-690) and the piece's single arc (571) are the code's form-awareness; the genre's beginning
convention is named here.

| Form / genre | What its beginning must do | Example |
|---|---|---|
| **Ballad** | Set the scene and the character; the first note is narrative, not virtuosic; a clean, singable entry that the story hangs on. The ballad's first line is its thesis. | "The Tyger's" first line; a folk ballad's opening. |
| **Dance** | Set the step and the meter; the first note is functional, leading the dancer; the downbeat or the anacrusis that launches the figure. | The gavotte's half-bar start; the minuet's upbeat. |
| **Rock** | Set the groove; the beginning is the riff or the drum fill's landing; struck, forward, on the beat; the power chord's entry. | A riff's first downbeat. |
| **Symphony** | The movement's opening gesture: the slow introduction's free beginning, or the sonata-form's theme statement; the beginning is a statement that the whole movement develops. | Beethoven's Fifth fate-motif; a symphony's slow intro. |
| **Étude** | State the figure being trained; the beginning is the étude's *raison d'être* — the arpeggio, the octave pattern, the trill — repeated and varied. | Chopin Op. 10 No. 1's arpeggio. |
| **Poem (recitation / art song)** | The first word's meaning carries the phrase; the beginning follows the text's ictus and the poem's breath; the singer's `onset` and `cons` levers. | A lied's first line; a recitative's entry. |
| **Nocturne** | A held, breathing-in slow chord or a cantabile entry over an arpeggiated accompaniment; the beginning is a mood, a night-sound, not an attack. | Field's and Chopin's nocturnes (Wikipedia, *Nocturne*): "a cantabile melody over an arpeggiated, even guitar-like accompaniment." |
| **Concerto** | The soloist's entry: either the orchestral tutti's statement (the solo waits) or the solo's cadenza-like free entry; the beginning is a dialogue. | A concerto's exposed first entry. |
| **Sonata / period** | The antecedent's clean, closed beginning so the consequent's reply is felt; the beginning is half a sentence. | Mozart's period openings. |
| **Fantasia / cadenza** | Free, unmetered, the beginning inventing the form as it goes; no downbeat, no repeat. | A cadenza's opening. |

The form's rule: **the beginning serves the form's first task.** A ballad's beginning narrates, a dance's
begins steps, a nocturne's beginning moors a mood. The code's phrase segmentation is form-blind (it segments
by rests and phrase length, not by genre); the genre's beginning convention is a gap (§6).

### Lens 3 — How much vibrato on the first note

Vibrato at the beginning is a style signal, and the code models it precisely. The director's vibrato
(`src/director.cc:1895-1911`) sets the depth, the delay into the note, and the rate per era:

- **Baroque:** vibrato only on notes at least a beat long and at least 0.5 s, with a 0.35 s delay before it
  begins (`director.cc:1899-1902`, depth 0.6). The baroque first note is *straight* — vibrato is earned, not
  given. A baroque phrase begins without vibrato.
- **Romantic:** vibrato from 0.25 s, delay 0.12 s, depth up to 1.0 (`director.cc:1903-1906`). The romantic
  first note may carry vibrato almost at once — but even here, the *attack* is usually straight and the
  vibrato blooms after it (the singer's `vlate` lever: "later: crooning, haunting; sooner: operatic").
- **Other (classical, modern):** vibrato from 0.3 s, delay 0.2 s, depth `vibBase` (`director.cc:1907-1909`).

The climax note gets 1.3× the vibrato, the phrase's last note 0.7× (`director.cc:1908`): the beginning is
not the climax, so it does not get the extra vibrato. The singer's delivery table refines this per delivery:
`vib` (depth) and `vlate` (delay into the note). The `haunting` delivery is "hollow, straight-toned" (vlate
1.5 — vibrato very late, almost none at the start); `operatic` is "the classical mix as the pedagogy has it"
(vlate 0.8 — vibrato sooner); `crooning` (vlate 1.3) and `languid` (vlate 1.4) bloom the vibrato late. The
rule: **the first note is usually straighter than the notes that follow it** — the vibrato is a property of
the phrase's body, not of its entry, except in the romantic and operatic styles where it blooms early. A
beginning that starts with full vibrato announces the phrase before it has said anything.

### Lens 4 — On-beat, off-beat, and position within the bar

Where the first note falls in the bar is its metrical identity, and the code's `weight(tick)`
(`src/director.cc:975-995`) is the meter's weight per position:

- **Downbeat (pos 0):** weight 1.0 — the heaviest start; the phrase begins with the bar.
- **The gavotte's and bourrée's half bar (pos = bar/2):** weight 0.8 — a mid-bar start that is nearly a
  downbeat; the gavotte's phrases begin here (the owner's note, Phrasing.md 2.4).
- **The sarabande's second beat (pos = div):** weight 0.75 — the sarabande leans on its second beat, so a
  phrase beginning there is leaned-on, not downbeat.
- **Other beats (pos % div == 0):** weight 0.35 — a beat start, lighter than the downbeat.
- **Weak beats / offbeats:** 0.1 or 0.0 — a phrase beginning on a weak beat is light, an anacrusis.

The **anacrusis (upbeat, pickup)** is the code's `kOnward` springboard (`director.cc:1650-1652`): "a short
note after a rest, into a longer one on a stronger beat, is the springboard, not ghosted" — the anacrusis gets
a small push (`+0.05 * kOnward`) so it leans into the downbeat it launches. Wikipedia (*Anacrusis*) defines it
as "the span from the beginning of a group to the strongest beat in the group" (Lerdahl & Jackendoff), and a
recurring anacrusis "is a common means of weighting the first beat." The anacrusis is the most graceful kind
of beginning: it is motion toward the downbeat, not a stop on it.

The rule: **the first note's weight is its position's weight, and an anacrusis leans into the beat it
launches.** A phrase beginning on the downbeat is declarative; one beginning as an anacrusis is propulsive;
one beginning mid-bar (the gavotte) is dance-functional. The code models all three through `weight` and
`kOnward`; what it does not model is the *hypermetric* level (a phrase beginning on the hyper-downbeat of a
four-bar group) — a gap.

### Lens 5 — Time signature and meter

The meter sets how the first note is felt, and the code distinguishes **simple** (4/4, 3/4, 2/4) from
**compound** (6/8, 9/8, 12/8) meter (`src/director.cc:919-933`, the compound detection; overridden by the
file's own `compoundSig`, `src/director.h:110`, MIDI time signature 0x58, `src/midifile.cc:343`). A written
6/8 gigue and a 3/4 cannot be told apart by onset counting alone — the critic heard BWV 1007's Gigue "in 3/4"
when it is really a compound dance (owner note, 2026-12-07). The meter's effect on the beginning:

- **4/4 (simple quadruple):** the downbeat is the strongest; a phrase beginning on the downbeat is
  declarative; the backbeat (beat 3) is a secondary start. The code's `weight` gives pos 0 = 1.0, pos =
  bar/2 = 0.6.
- **3/4 (simple triple):** the waltz; the downbeat is heavy, beats 2-3 lighter; a phrase beginning on the
  downbeat sweeps across the bar. The minuet (3/4 "felt in one") and the sarabande (3/4, second beat leaned)
  are the code's two 3/4 dances (975-995).
- **12/8 (compound quadruple):** the blues and the barcarolle; four dotted beats, each with a subdivision;
  the beginning may be on a dotted beat or on the "shovel" (the shuffled subdivision). The code's compound
  detection covers 12/8 (`director.cc:919-933`), but the *blues* shuffle's beginning (the laid-back dotted
  entry) is only in the singer's `laid_back` lag.
- **6/8 (compound duple):** the gigue and the shepherd's song; two dotted beats; the gigue's lilt is on each
  dotted beat's first note (`director.cc:986`, the gigue's weight 0.45 on the dotted beat). A 6/8 beginning
  is lilting, not straight.
- **9/8 (compound triple):** three dotted beats; the dance-like 9/8 (the tarantella, the barcarolle); the
  beginning may be on the first dotted beat or lean across.
- **7/8, 5/4 (asymmetric / odd):** the Balkan, Turkish, and Indian meters; the bar is unequal (7/8 = 2+2+3
  or 3+2+2; 5/4 = 3+2 or 2+3). A phrase beginning in an odd meter begins on the long grouping's first beat,
  and the "downbeat" is felt across the unequal bar. **"Take Five" (5/4) begins on the long beat.** The code
  has *no* asymmetric-meter handling — only simple and compound (919-933); an odd meter is a gap (§6).
- **8/8, 7/4, 11/8, and other complex meters:** the code's compound detection handles 6/8, 9/8, 12/8 (the
  dotted-beat families) but not 5/4, 7/8, or the genuinely complex; these are gaps.
- **Free / unmetered (the taqsim, the cadenza, the Rite's opening):** no downbeat; the beginning is not on a
  beat. The code's `gFreeTime` (75-79) is the soloist's free time, the closest thing; a true unmetered
  beginning is a gap.

The meter's rule: **the first note is felt against the bar's grouping, and an odd meter's beginning is felt
across the unequal bar.** The code honours simple and compound meter and the five baroque dances; the odd and
complex meters and the free beginning are not implemented.

### Lens 6 — Low versus high: the first note's register

The first note's register changes its attack, its preparation, and its meaning, in two ways: the note's
position in the *instrument's* range, and the note's position in the *phrase's* contour.

**In the instrument's range.** A low first note needs more preparation (more air, more bow, a slower attack)
and carries a darker, grounded character; a high first note needs less attack and carries a brighter,
floating one. The code's wind aim (`HeldAim::step`, heldaim.h:56-70) lifts the instrument with loudness and
*high* register (`6 * deg * high`), and the singer's passage model (`sing_registers.cc`) crosses from the
thick (chest) to the thin (head) mechanism — a low first note is chest, a high one head. The delivery table's
`hold` lever ("the time a low note in a dip is held before it leans into the chest") and `deep` ("keys the
head mix carries down in a dip") are exactly this: a low beginning is held, a high one is light. The rule:
**a low first note is prepared and held; a high first note is entered lightly.**

**In the phrase's contour.** The director's climax is the melody's highest note (`director.cc:697-720`), and
the piece is "a single arc toward its climax" (571). A phrase beginning *low* and climbing to the climax is
a different gesture from one beginning *at* the climax and descending. The first note's register relative to
the phrase's climax sets the phrase's direction:

- A phrase beginning **low, far below the climax** is a climb; its first note is grounded, and the phrase
  gathers momentum toward the top. The beginning is a launch.
- A phrase beginning **near the climax** (the climax is early) is a peak-then-fall; its first note is the
  phrase's highest point, and the phrase descends. The beginning is the peak.
- A phrase beginning **high and staying high** (the climax is the first note's register) is a sustained
  brightness; the beginning sets a high plateau.

The rule: **the first note's register relative to the phrase's climax is the phrase's direction.** The code
knows the climax (697-720) but does not yet shape the *beginning* against it — the first note's register is
not modulated by the phrase's goal. A gap (§6).

### Lens 7 — The phrase that carries the piece's climax

The phrase containing the piece's climax begins differently from all others, because it is the piece's
destination. The director's piece-wide climax `top` (697-720) is the highest note of the whole piece; the
phrase that contains it is the arc's goal. Its beginning is prepared more than any other:

- **A larger breath and a stronger aim** — the wind player's `newPhrase` pose (heldaim.h:50) is re-drawn, the
  bow set deeper, the embouchure formed with more care.
- **A longer or heavier anacrusis** — if the climactic phrase begins as an anacrusis, it leans harder into
  the downbeat that launches the climb.
- **The first note may sit lower** to leave room to rise — a phrase that begins near its climax has nowhere
  to go but down; a phrase that begins low and climbs earns the climax. The composer's choice, but the
  performer must feel the direction in the first note.
- **The rubato gathers** — the director's phrase-final slow (`PJ_PHRASE_FINAL_SLOW`, 2722) lengthens the last
  1.5 beats; the climactic phrase's *beginning* may be slowed too, the whole phrase held while the climax is
  approached.

The rule: **the climactic phrase's beginning is the piece's launch — prepared, angled toward the top, and
held while the climb is approached.** The code's climax detection (697-720) and the piece's single arc (571)
know where the climax is; the *beginning* of the climactic phrase is not yet specially prepared. A gap (§6).

### Lens 8 — Microtiming: when early, when late

The first note's timing against the beat is one of the most expressive and most invisible choices, and the
code models it richly for the singer and barely at all elsewhere. The singer's delivery table
(`singer/deliveries.table`) gives each delivery a `lag` (ms the heavy syllables sit behind the beat; negative
= ahead: "urgent, barking") and the singer code applies it (`kLaybackMs`, `src/jazzsinger.cc:4034`; the
lay-back is gated by `licence[kLayerTime] >= 2`). The spread:

| Delivery | Lag (ms) | Character |
|---|---|---|
| `drawling` | +60 | elongated, relaxed, far behind |
| `languid` | +50 | slow, unhurried |
| `laid_back` | +40 | low tension, effortless |
| `crooning` | +30 | smooth, close-mic |
| `sultry` / `bluesy` / `soulful` | +20..30 | low-register, languid, gospel bends |
| `haunting` | +20 | hollow, straight-toned |
| `plaintive` / `wistful` | +15 | pleading, trailing |
| `groovy` | +10 | tight pocket, a slight lay-back |
| `neutral` / `operatic` | 0 | the school's own |
| `bouncy` / `staccato` / `declamatory` | −10 | light, detached, crisp |
| `snarling` / `raucous` / `rowdy` | −10 | raised larynx, harsh |
| `barking` / `ferocious` | −20 | short shouted attacks, urgent |
| `urgent` | −25 | forward-leaning, insistent |

The rule: **the lay-back styles (blues, soul, crooning) begin *behind* the beat — the first note leans late;
the forward styles (urgent, barking, bluegrass drive) begin *ahead* of the beat — the first note pushes.**
The singer also models the *early* singers: `PJ_SINGER_EARLY` (15 ms for female voices, 28 ms for male,
`jazzsinger.cc:4053-4055`) — some singers simply begin earlier than the beat. The classical "leaning" into
the downbeat (a slight lateness on the first note, a snap on the downbeat) is the same lens. Elsewhere in the
code, microtiming at the phrase start is not modelled: the instruments play on the grid. The singer's rich
microtiming is a model for the rest (§6, and the gap list).

### Lens 9 — Solo versus ensemble

The same phrase beginning is a different gesture when the player is alone. The director's `gFreeTime`
(`src/director.cc:75-79`, "the soloist's own time"; the owner, 2026-12-06: "allowing the director to give
full freedom for the soloist") and the `soloBow` / `bowSolo` distinction (`director.cc:571-577`, "a solo has
no texture to terrace", "a soloist's time") are the code's solo lens. The divergence:

- **The soloist's beginning is free.** The cadenza-like entry, the rubato's first note, the breath taken at
  the player's own pace — a soloist's phrase may begin late, early, or in free time, and no ensemble is
  disrupted. The Rite's opening, the cadenza, the taqsim, the honkyoku's single tone: all solo beginnings,
  all free.
- **The ensemble's beginning is together.** The section's unified attack, the conductor's beat, the "pick-up
  together" — an ensemble's first note must land as one, and its microtiming is constrained by the ensemble.
  A gavotte's half-bar start is together across the section; a rock riff's downbeat is struck by all.
- **The soloist's first note carries more.** With no texture to hide in, the soloist's first note is the
  whole statement: more preparation, more aim, more of the phrase in the first note. The bowed solo's slur
  first note is "lifted" (`director.cc:2093`), the harpsichordist's articulation differs from the solo string
  player's (571), the wind's aim is re-posed (`heldaim.h:50`).
- **The soloist may begin where the ensemble would not.** A solo cadenza begins mid-phrase, free, without a
  downbeat; an ensemble phrase begins on the beat. The solo's beginning is the phrase's *private* entry.

The rule: **the soloist's beginning is freer, bigger, and can break the meter; the ensemble's is together and
bound to the beat.** The code's `gFreeTime` and `soloBow` are the solo lens; applying the solo's freedom to
more instruments (the cadenza-like entry, the free first note) is a gap (§6).

## 4. Instrument by instrument, in GM order

The same shape as `PhrasingEnd.md` §4: for each instrument, what its culture expects of the *first note*,
what the code does today (with `file.cc:line`), and what is missing. The lens of §3 is applied to each. GM
programs 1-128 in sixteen families of eight, then the project's non-GM extras (§5). The beginning questions
are the three of §1 — the preparation, the attack, the first note's place in the meter — read through the
nine lenses of §3.

### Piano (1-8)

The piano's beginning is a *strike*: the hammer hits the string at the moment of the key's descent, and the
note cannot be shaped after the attack the way a bow or a breath can. The culture's conventions:

- **The attack is the beginning.** There is no breath before a piano note (the pedal may lift, the hand may
  hover, but the sound begins with the strike). The graceful beginning is the *weight* of the strike — the
  downbeat's down-weight, the anacrusis's lean — and the *speed* of the key's fall. A heavy, slow-struck
  downbeat; a light, fast-struck anacrusis.
- **The nocturne and the ballad begin with a held chord or a cantabile entry** (Lens 2): the first note is
  not struck but *placed*, the hand resting into the key so the sound blooms without a click. Chopin's
  nocturnes begin this way — a singing first note over an arpeggiated accompaniment.
- **The étude begins with the figure** (Lens 2): the arpeggio, the octave pattern, the trill — stated cleanly
  so the whole étude's training is latent in it (Schoenberg's *Grundgestalt*).
- **Vibrato: none.** The piano has no vibrato of its own; the "vibrato" is the tunefulness of the string or
  the player's touch. The first note is straight by nature.
- **The pedal is the preparation.** A soft pedal or una corda before the downbeat darkens the first chord; a
  lifted pedal makes the anacrusis crisp. The code's `softPedal` (`src/pianoinst.cc:1379`) is not
  phrase-driven; a phrase-start pedal change is a gap.

**What the code does today.** The piano's phrase handling is in `src/pianoinst.cc` and the director's cues.
The director sets `kCuePhraseStart` (`src/director.cc:1887`) and `kCueAccent` (1654) on the first note; the
piano reads the accent for the strike's weight. The vib model (1895-1911) does not apply (no vibrato). The
`PJ_NOTE_END` / phrase-end taper (PhrasingEnd.md) is the release; the *beginning* is the accent, which the
piano honours through `kCueAccent`. The harpsichord and clavi (variants, §5) change registration only between
phrases (`src/harpsichord.cc:413,430`), so a phrase's first note may carry a new registration — the
beginning is marked by the change.

**What's missing.** The held, placed first note (the nocturne's cantabile entry) — the piano's beginning is
always a strike, never a placement. The phrase-start pedal change. The étude's figure-statement emphasis. The
ballad's narrative first note. These are the piano's beginning gaps (§6).

### Chromatic percussion (9-16: vibraphone, marimba, dulcimer, celesta, glockenspiel, xylophone, timpani)

The mallet instruments' beginning is a *strike* like the piano's, but with a different decay and a different
culture:

- **The vibraphone and marimba begin with a full, resonant strike** — the mallet's weight and the bar's
  resonance; the graceful beginning is the strike's *center* (the mallet's sweet spot), not its speed. The
  marimba's warm, rolling beginning; the vibraphone's bell-like, sustained one.
- **The celesta and glockenspiel begin with a light, high strike** — the bright, floating entry; the
  preparation is the mallet's lift, the attack the sparkle.
- **The xylophone begins with a dry, sharp strike** — the crisp, clipped entry; the graceful beginning is the
  mallet's bounce.
- **The dulcimer begins with a struck, hammered entry** — the hammered dulcimer's bright attack; the
  beginning is the hammer's fall.
- **The timpani begin with a roll or a stroke** — the tuning and the roll are the preparation; the stroke is
  the beginning. The timpani's phrase beginning is often a *roll* that swells into the downbeat (the
  orchestral tremolo), or a single stroke after a roll's decay.
- **Vibrato: none** (the mallet instruments have no vibrato; the vibraphone's motor is a tremolo, not a
  vibrato, and it is a property of the sustained note, not the beginning).

**What the code does today.** The mallet instruments read `kCueAccent` for the strike's weight. The timpani
(`src/timpani.cc`) has no `kCuePhraseEnd` or `kCuePhraseStart` usage (confirmed absent); the timpani's
beginning is the stroke's accent. The dulcimer's tremolo slowing at a cadence (`src/pianoinst.cc:1363`) is an
ending; its beginning is the strike. The vibraphone-25r (a non-GM variant, §5) is a richer model.

**What's missing.** The rolled beginning (the timpani's tremolo into the downbeat, the marimba's roll); the
mallet's sweet-spot placement; the celesta's light-lift preparation. The mallet instruments' beginnings are
strikes without preparation — a gap.

### Organ (17-24)

The organ's beginning is unique among the instruments: **the note begins when the pipe speaks, and the
preparation is the registration change and the bellows' pressure.** The organ's conventions:

- **The registration is the preparation.** A phrase's first note may carry a new registration (a new set of
  stops), and the change *is* the beginning's mark. The organ's beginning is the registration move as much as
  the key's descent.
- **The attack is the pipe's speech** — some pipes speak quickly (the mixture, the trumpet), some slowly (the
  flutes, the reeds' speech). The graceful beginning honours the pipe's speech: a slow-speaking flute's first
  note is entered gently, a quick-speaking mixture's is struck.
- **The manual keyboard's beginning is the key's descent; the pedal's is the foot's.** The pedal's first note
  (the bass's entry) is often the phrase's foundation — a held, Weighty beginning.
- **Vibrato: none** (the organ has no vibrato; the expression is the registration and the bellows).
- **The breath is the bellows** — the organ "breathes" through the bellows' steady pressure, not a gasp. The
  beginning is not preceded by a breath but by the registration's settle.

**What the code does today.** The organ's phrase handling is in `src/organplan.cc`, which segments phrases in
8-bar units (688-711) but has **no breath, no lift, and no `kCuePhraseEnd` code at all** (confirmed absent —
the organ does not read the phrase-end cue). The organ's beginning is therefore only the key's descent and
the registration; there is no phrase-start preparation beyond the registration change. The harpsichord's
registration change between phrases (`src/harpsichord.cc:413,430`) is a model the organ lacks.

**What's missing.** The registration move at the cadence and at the phrase start; the key-release articulation
(the organ's "breath" between phrases); the pipe's speech honoured in the attack. The organ's beginning is the
weakest in the project — no phrase-end and no phrase-start handling (§6, and PhrasingEnd.md's top gap).

### Guitar (25-32: acoustic, electric, flamenco, nylon, steel, 12-string, etc.)

The guitar's beginning is a *pluck* or a *strum*, and the culture's conventions are rich:

- **The flamenco beginning is the *remate* or the *falta*** — the rasgueado's strum, the alzapúa's
  thumb-tap; the beginning is percussive and rhythmic, leading the *compás* (the 12-beat cycle). The
  flamenco guitar's first note is a strum that sets the *palos*' rhythm.
- **The folk and pop beginning is the arpeggio or the riff** — the fingerstyle's broken chord, the pick's
  downstroke; the beginning is the figure that the verse hangs on.
- **The electric guitar's beginning is the power chord or the riff** — struck, forward, on the beat (Lens 2,
  rock); the beginning is the groove's launch.
- **The slide guitar begins with a slide** — the note is approached from below, bent up; the beginning is a
  glide, not a strike (the blues bend, Lens 1).
- **The 12-string's beginning is the jangle** — the doubled strings' shimmer; the beginning is bright and
  sustained.
- **Vibrato: the bent string** — the guitar's vibrato is the string's bend after the note; the first note is
  usually straight, the vibrato earned later (as in the voice).

**What the code does today.** The guitar is in the band's pluck group (`kBandPluck`, `src/band.cc:125`:
guitar, banjo, koto, sitar, shamisen, dulcimer). The guitar reads `kCueAccent` for the pluck's weight; the
banjo's cadence hold (`src/banjoplan.cc:231-233`) is an ending. The guitar's *beginning* — the strum's
weight, the riff's drive, the slide's glide — is not specially modelled; the flamenco *remate* and the
compás are absent. The slide guitar's bend is a variant (§5).

**What's missing.** The flamenco *compás* and the *remate*'s beginning; the riff's forward drive (the
bluegrass/rock "ahead of the beat" beginning, Lens 8); the slide's glide-in; the fingerstyle's placed first
note. The guitar's beginnings are plucks without rhythmic context — a gap.

### Bass (33-40: acoustic, electric, fretless, synth, etc.)

The bass's beginning is the foundation's entry — the lowest voice's first note, which grounds the phrase's
register (Lens 6). The conventions:

- **The acoustic bass (pizzicato or arco) begins with the note's weight** — the pizzicato's pluck, the arco's
  bow set; the beginning is grounded, dark, and the phrase's floor.
- **The electric bass begins with the pick's attack or the finger's pull** — the funk's syncopated beginning,
  the rock's downbeat root; the beginning is rhythmic, forward.
- **The fretless bass begins with a slide** — the note approached from below, the glide-in; the beginning is
  a bend (the blues/soul lens).
- **The synth bass begins with the filter's sweep or the envelope's attack** — the beginning is the sound's
  shape; a slow-attack pad bass begins breathed, a fast-attack synth bass begins struck.
- **The low register needs more preparation** (Lens 6): a low first note is held, grounded, entered with more
  air/bow; the delivery table's `hold` and `deep` levers are this.

**What the code does today.** The bass is in the band's pluck group (`kBandPluck`, `band.cc:125`). The
fretless bass (`src/fretless.cc`) and the electric bass (`src/ebass.cc`) have no `kCuePhraseEnd` or
`kCuePhraseStart` usage (confirmed absent); the bass's beginning is the note's accent and the band's groove.
The synth bass variants (§5) are envelope-shaped.

**What's missing.** The fretless's glide-in; the funk's syncopated forward beginning; the low note's held
preparation; the bass's role as the phrase's register floor (Lens 6). The bass's beginnings are accents
without groove context — a gap.

### Strings (41-48: violin, viola, cello, double bass, harp, guitar, tremolo, pizzicato)

The bowed strings' beginning is the most modelled in the project, because the bow's set and the phrase's
contour are one gesture. The conventions:

- **The bow is set on the string before the note** — the preparation is the bow's contact, the *angle* and
  *speed* at which it bites. The graceful beginning is the bow's *placement*: near the bridge (bright,
  incisive) or over the fingerboard (warm, veiled).
- **The downbow on the downbeat, the upbow on the upbeat** — the bow's direction is the meter's; the
  anacrusis is an upbow lifting into the downbeat's downbow.
- **The slur's first note is lifted** (`src/director.cc:2093`, the bowed solo's slur first note) — a two-note
  slur's first note is the strong, lifted one; the phrase's beginning within a slur is accented.
- **The solo string player's beginning is freer than the harpsichordist's** (`director.cc:571`, "a solo has no
  texture to terrace", "a soloist's time") — the solo's first note may lean, scoop, or be placed; the
  ensemble's is together.
- **Vibrato blooms after the attack** (Lens 3): the string's vibrato is earned, not given; the baroque first
  note is straight, the romantic one blooms. The code's vib model (1895-1911) and the bow's `taper`/`lean`
  (`src/bowing.cc:21`) model this.
- **The harp's beginning is the pluck** — the harp's first note is a plucked string's resonance; the
  preparation is the hand's position, the attack the pluck's angle.

**What the code does today.** The bowed strings are the project's best-modelled instrument. The director's
bell articulation (`src/director.cc:2152-2226`) shapes the bow's attack and release; the slur's first note is
lifted (2093); the bow's `taper` at a phrase end (`src/bowing.cc:21`, PhrasingEnd.md); the `leanOn` of the
harp (`src/harpinst.cc:594`). The `PJ_BELL_*` knobs (`research/bow_landing.md`: "a phrase's last note 0.25")
are endings; the *beginning* is the bow's set and the slur's lift. The harp's `leanOn` (594) is a beginning
model — the hand leans into the pluck.

**What's missing.** The bow's *placement* (bridge vs. fingerboard) as a phrase-start choice; the anacrusis's
upbow lift; the solo's freer first note (the cadenza-like entry) beyond `gFreeTime`; the harp's pluck angle.
The strings' beginnings are well-modelled but the *beginning-specific* choices (placement, anacrusis bow) are
not yet separated from the ending's.

### Ensemble (49-56: strings ensemble, brass ensemble, synth strings, choir, orchestra, etc.)

The ensemble's beginning is the **together attack** (Lens 9): the section's first note lands as one, shaped
by the conductor's or director's beat. The conventions:

- **The orchestral tutti begins with the conductor's beat** — the preparation is the baton's lift, the attack
  the section's unified strike. The graceful beginning is the *unison's* cleanliness.
- **The choir begins with a breath** — the choirs's first note is preceded by an audible breath (the
  conductor's inhalation); the beginning is the breath as much as the note. This is the choir's signature
  beginning, and the jazz singer's model (PhrasingEnd.md's top gap: the choir's phrase-end breath).
- **The synth ensemble begins with the pad's swell** — the ensemble's first note is a pad's slow attack; the
  beginning is breathed, not struck.
- **The string orchestra's beginning is the section's bow unison** — all bows move together; the first note is
  the section's unified gesture.
- **Vibrato: the section's blend** — an ensemble's vibrato is blended, not individual; the first note is
  straighter than a solo's (the blend is the ensemble's sound).

**What the code does today.** The choir (`src/choir.cc`) breathes before the entry (`choir.cc:69,296`) — the
choir's phrase-start breath is modelled. The ensemble's together-attack is the director's cue to all parts at
once (`kCuePhraseStart` set on each part's first note, `director.cc:1887`). The synth ensemble's swell is the
pad's attack envelope.

**What's missing.** The conductor's beat as a visible preparation; the section's unified bow unison as a
phrase-start choice; the ensemble's blended vibrato at the beginning. The choir's breath is the model; the
rest of the ensemble's beginnings are not yet phrase-start-aware.

### Brass (57-64: trumpet, trombone, tuba, French horn, etc.)

The brass's beginning is the **embouchure's set and the breath's entry** — the lip's vibration begins with
the air, and the graceful beginning is the air's *shape* before the note's fullness. The conventions:

- **The breath is the preparation** — the brass player breathes before the first note, and the breath's
  *size* and *calm* set the beginning's character. A large, calm breath for a grand beginning; a small, quick
  one for a light entry.
- **The embouchure's set** — the lip's aperture and tension at the first note; the "lip buzz" or "lip
  slur" into the note is the brass's preparation (the slide trombone's slide set, the trumpet's valves
  pressed).
- **The bell's aim** — the brass's bell points at the phrase's goal; the horn player's bell aim
  (`src/hornplayer.cc:923-926`, `to += 10 * deg * min(1, sinceOn_/0.8)`) is the phrase's *body*, but the
  bell's *set* at the beginning is the preparation.
- **The accent is the attack's weight** — the downbeat's down-weight, the anacrusis's lean; the brass's
  "swell" (a crescendo into the note) is a beginning choice.
- **Vibrato: none** (the brass has no vibrato of its own; the "vibrato" is the player's hand or the
  microphone's; the first note is straight).

**What the code does today.** The brass reads `kCueAccent` for the attack's weight. The horn player's bell aim
and seated sway (`src/hornplayer.cc:908,925,958`; `HeldAim::stepSeated`, heldaim.h:105+) are the phrase's
body and end; the horn's `sway_.newPhrase()` (`hornplayer.cc:929,978`) re-poses the bell at a phrase start —
the brass's beginning preparation. The wind's aim (`HeldAim`, heldaim.h:36+) re-poses at `newPhrase()`
(heldaim.h:50) for all winds, brass included.

**What's missing.** The breath's size and calm as a phrase-start choice; the lip slur / lip buzz into the
note; the bell's *set* at the beginning (vs. its aim during the phrase); the swell into the note. The brass's
beginning re-poses (newPhrase) but does not yet shape the breath or the lip entry — a gap.

### Reed (65-72: saxophone, clarinet, oboe, bassoon, recorder, shakuhachi, duduk, etc.)

The reed's beginning is the **breath's entry and the embouchure's set** — like the brass, but with a reed's
quicker speech and a richer tradition of the breath as music. The conventions:

- **The breath is the preparation, and it is audible** — the reed player's breath before the first note is
  part of the phrase (the jazz singer's aspirate onset, the shakuhachi's breath-tone). The graceful beginning
  lets the breath be heard.
- **The embouchure's set and the "pick-up" of the reed** — the reed's speech at the first note; the clarinet's
  "pick-up" tongue, the saxophone's "pick-up" or breathy entry, the oboe's reed's set.
- **The scoop and the fall** — the jazz reed's beginning often scoops up to the note (the blues bend, Lens 1)
  or falls into it; the singer's `scoop` lever is this.
- **Vibrato: the reed's finger vibrato** — blooms after the attack (Lens 3); the baroque first note is
  straight, the jazz one may scoop into vibrato.
- **The duduk and the shakuhachi begin with the breath as tone** — the duduk's beginning is a sob (the
  falling gliss, `src/reedplayer.cc:594-597` is the *end*; the beginning is the breath's sob); the
  shakuhachi's is a single tone settling into *ma* (Lens 1, Japanese).

**What the code does today.** The reed is the project's best-modelled wind. The reed player's fall
(`src/reedplayer.cc:586-592`, `PJ_SAX_FALL`: forced at phrase ends in jazz/pop/amped) and the duduk's sob
(594-597) are endings; the *beginning* is the breath's entry, modelled by the wind's aim (`HeldAim::newPhrase`,
heldaim.h:50) re-posing at each phrase, and the singer's onset/scoop levers (`singer/deliveries.table`) for
the voice. The reed reads `kCueAccent` for the attack's weight. The shakuhachi's *muraiki*
(`src/player.cc:1036`) is the breath-tone's settling.

**What's missing.** The audible breath as a phrase-start choice (the breath's size and calm); the scoop into
the note (the blues bend) for the reed (the singer has it, the reed does not); the duduk's sob at the
*beginning* (the code has it at the end); the shakuhachi's *ma* doctrine. The reed's beginnings re-pose
(newPhrase) and accent, but the breath-as-music and the scoop are not yet modelled — a gap.

### Pipe (73-80: flute, pan flute, recorder, whistle, ocarina, piccolo)

The flute's and pipe's beginning is the **airy breath's entry** — the flute's first note is largely breath,
and the graceful beginning is the breath's *edge* (the "airy" beginning vs. the "core" beginning). The
conventions:

- **The breath is the tone** — the flute's first note is breath first, tone second; the graceful beginning
  lets the air be heard (the airy entry) or drives it (the core entry). The code's wind aim and the
  breathy/air levers (`singer/deliveries.table`: `air`, `sq`) are this.
- **The tongue's articulation** — the flute's "tu" or "du" tongue at the first note; the graceful beginning's
  articulation is light, not heavy.
- **The pan flute and the ocarina begin with the breath's direct entry** — no reed, no tongue; the beginning
  is the breath's shape.
- **The recorder's beginning is the tongue's or the breath's** — the recorder's "du" tongue or a breathy
  entry; the code's recorder breath (`PJ_RECORDER_BREATH`, 0.4 s) is the breath before the entry.
- **Vibrato: the flute's finger or wrist vibrato** — blooms after the attack; the first note is straight.

**What the code does today.** The flute and pipes read `kCueAccent` for the attack's weight. The wind's aim
(`HeldAim`, heldaim.h:36+) re-poses at `newPhrase()` (50) — the piccolo's aim trim (`PJ_PICC_AIMTRIM`,
player.cc) is a variant. The recorder's breath (`PJ_RECORDER_BREATH`, 0.4 s) is the breath before the entry.
The breathy/air levers in the delivery table (`air`, `sq`) model the airy vs. core entry for the voice.

**What's missing.** The flute's airy-vs-core entry as a phrase-start choice; the tongue's light articulation;
the pan flute's and ocarina's breath-as-tone. The pipe's beginnings re-pose and breathe, but the airy/core
choice is not yet modelled — a gap.

### Synth lead (81-88: square, saw, sine lead, calliope, chirp)

The synth lead's beginning is the **envelope's attack** — the synthesizer's first note is shaped by the
envelope's attack time, and the graceful beginning is the envelope's *shape*: a slow attack breathes, a fast
attack strikes. The conventions:

- **The attack envelope is the preparation** — a slow-attack lead begins breathed (the pad-like entry); a
  fast-attack lead begins struck (the synth's bite). The beginning is the envelope's ADSR.
- **The filter's sweep** — the filter opening at the first note; the beginning is the filter's motion.
- **The pitch bend or portamento** — the note approached from below or above; the beginning is a glide (the
  blues bend, Lens 1).
- **Vibrato: the LFO** — the synth's vibrato is the LFO's depth and rate; the first note may carry vibrato
  from the start (the LFO is always running) or bloom (the LFO delayed).

**What the code does today.** The synth lead's beginning is the envelope's attack and the LFO; the director's
vib model (1895-1911) applies to the LFO's depth and delay. The synth lead reads `kCueAccent` for the
attack's weight. There is no phrase-start-specific envelope choice.

**What's missing.** The envelope's attack as a phrase-start choice (slow vs. fast per phrase); the filter's
sweep at the beginning; the pitch bend / portamento glide-in. The synth lead's beginnings are envelope-shaped
but not phrase-start-aware — a gap.

### Synth pad (89-96: strings, choir, synth brass, pad, warm pad, polysynth)

The synth pad's beginning is the **slow swell** — the pad's first note is a slow attack, and the graceful
beginning is the swell's *timing*: when the pad reaches fullness relative to the phrase's goal. The
conventions:

- **The slow attack is the preparation** — the pad breathes into the first note; the beginning is the swell,
  not the strike. The pad's first note is often the phrase's *atmosphere*, not its statement.
- **The release and the reverb's tail** — the pad's beginning is shaped by the previous phrase's tail (the
  reverb's decay); the graceful beginning lets the tail bloom into the new phrase.
- **Vibrato: the LFO's chorus** — the pad's vibrato is the chorus's width; the first note is straight, the
  chorus blooms.

**What the code does today.** The synth pad's beginning is the envelope's slow attack; the director's vib
model applies to the chorus. The pad-choir (a non-GM variant, §5) is a richer model. There is no
phrase-start-specific swell choice.

**What's missing.** The swell's timing as a phrase-start choice (the pad reaching fullness at the phrase's
goal); the reverb's tail blooming into the new phrase; the pad's role as atmosphere vs. statement. The synth
pad's beginnings are swells but not phrase-start-aware — a gap.

### Synth effects (97-104: rain, thunder, crystal, atmosphere, echoes, sfx)

The synth effects' beginning is the **noise's entry** — the ambient sound's first appearance, shaped by its
envelope and its texture. The conventions:

- **The noise's swell or strike** — the rain's slow swell, the thunder's sudden strike; the beginning is the
  noise's envelope.
- **The crystal and atmosphere begin with a shimmer** — the high, sparkling entry; the beginning is the
  texture's bloom.
- **The echoes begin with the dry sound, the echo follows** — the beginning is the dry entry; the echo is the
  phrase's body.

**What the code does today.** The synth effects' beginnings are envelopes and textures; the director's cues
apply to their accent. There is no phrase-start-specific choice.

**What's missing.** The noise's swell-vs-strike as a phrase-start choice; the texture's bloom timing. These
are ambient sounds; their beginnings are functional, not phrasal — a minor gap.

### Ethnic (105-112: koto, sitar, shamisen, bagpipe, fiddle, harmonica, etc.)

The ethnic instruments' beginnings are the most diverse, because each tradition has its own entry. The
conventions, by tradition (Lens 1):

- **The koto and the shamisen begin with the *kumi*dai* or the *sawari*'s buzz** — the plucked string's
  entry, the plectrum's strike; the beginning is the pluck's weight and the buzz's onset.
- **The sitar begins with the *alaap* or the *jor*** — the string's slow pull-me-up (the meend), the drone's
  grounding; the beginning is a glide from below, not a strike (Lens 1, Indian).
- **The bagpipe begins with the grace notes** — the taorluath, the birl; the beginning *is* the grace, the
  gracenote that ornaments the first note. The code's bagpipe drones (`src/designs.cc:1757`) are partial.
- **The fiddle begins with the double-stop or the dance's lilt** — the folk fiddle's first note leads the
  figure; the beginning is the dance's step.
- **The harmonica begins with the bend** — the overdraw or overblow's bend; the beginning is a bend, not a
  strike (the blues bend, Lens 1). The code's harmonica hand-end (`src/harmonica.cc:955-958`) is an ending.

**What the code does today.** The ethnic instruments are in the band's pluck or reed groups (`band.cc:125,137`).
They read `kCueAccent` for the attack's weight. The sitar's meend (the glide), the bagpipe's grace, the
harmonica's bend are not modelled as phrase starts.

**What's missing.** The sitar's meend glide-in; the bagpipe's grace as beginning; the harmonica's bend; the
koto's *kumi*dai*; the fiddle's dance lilt. Each ethnic tradition's beginning is a gap — the project's
biggest stylistic gap (§6).

### Percussive (113-120: taiko drum, melodic tom, clap, scratch, etc.)

The percussive instruments' beginning is the **stroke's strike** — the drum's first hit, shaped by the
stick's weight and the drum's head. The conventions:

- **The taiko begins with the *kumi*dai* or the stroke's set** — the drum's preparation (the stick's lift, the
  stance); the beginning is the stroke's weight.
- **The melodic tom begins with the mallet's strike** — the tuned drum's pitch at the first hit; the
  beginning is the stroke's pitch and weight.
- **The clap and scratch begin with the hand's entry** — the percussive hand's gesture; the beginning is the
  gesture's rhythm.
- **The drum fill's landing** — the fill's last stroke landing on the downbeat; the beginning is the fill's
  resolution.

**What the code does today.** The drum kit's fills end at phrase ends (`src/drumkit.cc:519`: the end score
`e%4` at phrase ends); the *beginning* of a phrase is the fill's landing, which the director's cue marks. The
percussive instruments read `kCueAccent` for the stroke's weight. The timpani's roll (a non-GM variant, §5) is
a richer model.

**What's missing.** The drum's preparation (the stick's lift, the stance); the fill's landing as a beginning;
the taiko's *kumi*dai*. The percussive beginnings are strikes without preparation — a gap.

### Sound effects (121-128: guitar cuts, bass drum, wind chime, car engine, bird, telephone)

The sound effects' beginning is the **effect's entry** — the sampled or synthesized effect's first appearance.
The conventions:

- **The effect's envelope is the beginning** — the car engine's rev, the bird's chirp, the telephone's ring;
  the beginning is the effect's shape.
- **These are not phrasal** — sound effects do not phrase; they appear. Their "beginning" is functional, not
  expressive.

**What the code does today.** The sound effects' beginnings are envelopes; the director's cues apply to their
accent. There is no phrase-start-specific choice, and none is needed.

**What's missing.** Nothing phrasal — these are not phrase instruments. A non-gap.

## 5. Non-GM variants

The project's non-GM extras (from `./pajupilli -inst`, after GM 1-128) and their beginnings, in the same
order as `PhrasingEnd.md` §5. The variants that change the beginning's lens are named; the rest inherit their
family's entry.

- **Clarinets (the extra clarinets, the bass clarinet):** the reed family's entry (breath, embouchure, scoop);
  the bass clarinet's low register needs more preparation (Lens 6).
- **Duduk:** the breath-as-sob entry (Lens 1, Armenian); the beginning is the breath's sob, the code has the
  sob at the end (`reedplayer.cc:594-597`), not the beginning — a gap.
- **Shawm, shehnai:** the double-reed's bright entry; the shehnai's nasal entry (`designs.cc:1696`).
- **Recorders (the extra recorders):** the tongue's or breath's entry; `PJ_RECORDER_BREATH` (0.4 s).
- **Ocarinas:** the breath's direct entry; the beginning is the breath's shape.
- **Wiener oboe, baroque oboe:** the baroque reed's straight first note (Lens 1, Baroque); vibrato earned.
- **Bassoons (the extra bassoons):** the low reed's preparation; `PJ_BASSOON_REACH` (heldaim.h:44).
- **Rotary trumpet, double horn, wiener horn, german trombone, f-tuba:** the brass family's entry (breath,
  embouchure, bell set); the horn's bell aim (`hornplayer.cc:923-926`).
- **Lead voices, synth-bass, acid-bass:** the synth family's entry (envelope, filter, LFO).
- **Melodic tom circuit:** the mallet's strike; the tuned tom's pitch.
- **Pad choir:** the slow swell's entry; the choir's breath (the model, `choir.cc:69,296`).
- **Classical viola:** the bowed string's entry (bow set, slur lift); the classical era's straight first note.
- **Kontra fiddle, waveguide:** the folk fiddle's dance lilt; the waveguide's physical model.
- **Upright piano, electric piano reed, clavi late, clavi early:** the keyboard family's strike; the clavi's
  registration change between phrases (`harpsichord.cc:413,430`), the clavi's cue-mute for a thin quiet phrase
  (`src/clavi.cc:690`, `PJ_CLAV_CUEMUTE`).
- **Drum variants (the extra drums):** the stroke's strike; the fill's landing.
- **Flamenco guitar, slide guitar:** the flamenco *compás* and the slide's glide (Lens 1, Spanish / blues).
- **Harpsichord variants, organ variants:** the registration's entry; the organ's key-release gap.
- **Blues harmonica:** the bend's entry (Lens 1, blues); `PJ_HARP_HANDEND` (`harmonica.cc:955-958`) is an end.
- **Tonewheel variants, vibraphone-25r, mbira:** the mallet's strike; the mbira's buzz and the vibraphone's
  motor.

## 6. Gaps and priorities

The beginnings that the code does not yet do, ranked by how much they would change a phrase's grace. The
models to follow are named (the project's own best-modelled instruments, and the researched traditions).

1. **The organ's phrase-start preparation** (the registration move, the key-release articulation). The organ
   has no `kCuePhraseEnd` and no `kCuePhraseStart` code at all (`organplan.cc:688-711`); its beginning is only
   the key's descent. *Model: the harpsichord's registration change between phrases (`harpsichord.cc:413,430`);
   the choir's breath (`choir.cc:69,296`).* **The top gap** (shared with PhrasingEnd.md).
2. **The choir's and ensemble's phrase-start breath as a first-class choice.** The choir breathes
   (`choir.cc:69,296`), but the breath's *size and calm* are not shaped by the phrase's goal (Lens 7, the
   climactic phrase's larger breath). *Model: the jazz singer's aspirate onset (`deliveries.table`: `onset`);
   the wind's `newPhrase` pose (`heldaim.h:50`).*
3. **The blues/jazz scoop at the phrase start for the reed and the guitar.** The singer has the `scoop` lever
   (`deliveries.table`); the reed and the guitar do not. *Model: the singer's scoop; the blues bend.*
4. **The odd and complex meters (5/4, 7/8, 8/8) and the free beginning.** The code handles simple and compound
   meter (`director.cc:919-933`) but not asymmetric; the odd meter's beginning is felt across the unequal bar.
   *Model: "Take Five" (5/4); the Balkan and Turkish meters; the Rite's free opening.*
5. **The anacrusis's bow direction and the flute's airy/core entry.** The strings' anacrusis is an upbow
   lifting into the downbeat; the flute's beginning is airy or core. Neither is a phrase-start choice.
   *Model: L. Mozart's light upbeat; the flute's airy entry.*
6. **The climactic phrase's prepared beginning.** The director knows the climax (`director.cc:697-720`) but
   does not prepare the climactic phrase's *beginning* (the larger breath, the angled first note, the held
   rubato). *Model: the piece's single arc (571); the rubato's phrase-final slow (2722).*
7. **The microtiming at the phrase start for the instruments.** The singer's lay-back and early levers
   (`jazzsinger.cc:4034,4053`) are rich; the instruments play on the grid. *Model: the delivery table's `lag`;
   the classical lean into the downbeat.*
8. **The ethnic traditions' beginnings** (the sitar's meend, the bagpipe's grace, the harmonica's bend, the
   flamenco *compás*, the taqsim's free exposition, the guqin's open strings, the honkyoku's *ma*). The
   project's biggest stylistic gap. *Model: the researched traditions (Lens 1); the code's partial bagpipe
   drones (`designs.cc:1757`).*
9. **The solo's freer beginning beyond `gFreeTime`** (the cadenza-like entry, the free first note, the
   mid-phrase start). *Model: `gFreeTime` (75-79); the bowed solo's lifted slur first note (2093).*
10. **The first note's register shaped against the phrase's climax** (Lens 6: a phrase beginning low and
    climbing vs. one beginning at the peak). The director knows the climax but does not shape the beginning
    against it. *Model: the piece's arc (571); the delivery table's `hold`/`deep`.*

## 7. References

**Project documents.** `Phrases.md` (the joins: Breath, Lift, Long breath, Fused, Elided, Overlapped);
`Phrasing.md` (the body of a phrase, velocity-as-information, the per-instrument status table);
`PhrasingEnd.md` (the last note, the release); `SingerDesign.md` (the singer's model, the deliveries);
`research/bow_landing.md` (the bow's landing and the phrase's last note); `research/singing_blues_gospel_soul.md`
(the blues and soul onsets); `research/singing_african_choral.md` (the isicathamiya's falling glissando);
`research/slurs.md` (the slurs and the lifted first note).

**Code.** `src/director.cc` (the cues: `kCuePhraseStart` 1887, `kCueAccent` 1654, `weight` 975-995, the
vibrato model 1895-1911, the climax 697-720, the dance detection 885-894, the compound detection 919-933,
`gFreeTime` 75-79, `soloBow` 571-577, `PJ_ONWARD` 1387); `src/heldaim.h` (`HeldAim::newPhrase` 50, `step`
56-70, `stepSeated` 105+); `src/hornplayer.cc` (the bell aim 923-926, the sway 929,978);
`src/reedplayer.cc` (the fall 586-592, the duduk sob 594-597); `src/player.cc` (the wind aim 882, the
shakuhachi *muraiki* 1036); `src/choir.cc` (the breath 69,296); `src/pianoinst.cc` (the softPedal 1379, the
dulcimer tremolo 1363); `src/harpsichord.cc` (the registration 413,430); `src/clavi.cc` (the cue-mute 690);
`src/organplan.cc` (the 8-bar phrases 688-711, no phrase-end/start code); `src/band.cc` (`kBandPluck` 125,
`kBandReed` 137); `src/designs.cc` (the shehnai 1696, the bagpipe 1757); `src/banjoplan.cc` (the cadence
231-233); `src/drumkit.cc` (the fills 519); `src/harmonica.cc` (the hand-end 955-958);
`singer/deliveries.table` (the `onset`, `lag`, `vib`, `vlate`, `scoop`, `cons` levers);
`src/jazzsinger.cc` (`kLaybackMs` 4034, `PJ_SINGER_EARLY` 4053-4055, `chooseDelivery` 3119).

**Web sources** (retrieved via the Wikipedia REST/raw API and the DuckDuckGo Instant Answer API; search
engines blocked bot requests). *Musical phrasing*; *Cadence (music)*; *Phrase (music)*; *Conclusion (music)*;
*Rubato*; *Fermata*; *Anacrusis* (the pickup, Lerdahl & Jackendoff's definition); *French overture* (Lully's
dotted start); *Nocturne* (Field and Chopin's cantabile entry); *Tristan chord* (the unresolved beginning);
*The Rite of Spring* (the high bassoon opening); *Ballad* (the narrative first line); *Étude* (the figure's
statement); *Dhrupad* (the four stanzas, the alaap); *Maqam* / *Taqsim* (the mode's free exposition);
*Cadenza*; *Shakuhachi* (the *ma*); *Gamelan* (the gong ageng); *Flamenco guitar* (the *remate*, the
*compás*); *Peak–end rule* (Kahneman).

**Treatises and masters** (paraphrases marked as such). C.P.E. Bach, *Essay* (1753); Leopold Mozart,
*Treatise* (1756); Quantz, *On Playing the Flute* (1752); Mattheson, *Der vollkommene Capellmeister* (1739);
Neuhaus, *Art of Piano Playing*; Galamian, *Principles of Violin Playing*; Flesch, *The Art of Playing*;
Moyse, *Complete Flute Method*; Richard Miller, *The Structure of Singing*; Schoenberg, *Fundamentals of
Musical Composition* (the *Grundgestalt*); the jazz chorus-ending and tag tradition; the Hindustani *sam* and
*tihi*; the flamenco *remate*; the gamelan *gong ageng*; the bagpipe gracenotes; the West African cut.
