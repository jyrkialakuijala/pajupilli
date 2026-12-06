# The singer: requirements, round 1 (the landscape of singing)

(All the singing documents and how they fit together: [Singing.md](Singing.md).)

The owner, 2026-12-06: "let's do a bit of design before we really start with the singer", and: "we'll need to first
complete the requirements, do a hazard analysis to guide our priorization, look at the general aesthetics on what
matters in singing to help with prioritzation".

**The process** (the owner, 2026-12-06): "I'd like the first round of requirements to relate to the general landscape of
singing and then start crystallizing it when we have some more understanding of the priorities -- and then I want to use
a better model for it (fable 5) and a team of experts looking into different aspects of the requirements. Once that is
ready, then I want to move to a design phase, also with a good model. Only after that it can be time for the
architecture and implementation."
1. **Round 1, this document:** the landscape of singing (section 0), and requirements drawn from it and from the owner's
   words, as candidates. A first hazard analysis and the aesthetics, to see the priorities.
2. **Round 2: the requirements crystallized** by a team of experts (section 6), on the better model.
3. **The design,** on a good model. `SingingODE.md` (the phrasing as an equation) and the plan in
   `PracticingSinging.md` are early notes for it, parked until then.
4. **The architecture and the implementation,** only after the design.

Nothing of the singer is changed before step 4. (A step-1 build of the equation was begun and taken out again on
2026-12-06; the tree's singer is as before it.)

Scope: the lead singer (src/jazzsinger.*, GM 86 and a score's sung parts), its harmony singers, and the voice model
under them (src/puhuja, a copy of the speech synthesizer). The choir (src/choir.*) shares the voice. Its own
requirements are not here, but a requirement marked **[choir too]** should hold for it.

Sources of each requirement: **[O date]** the owner's words; **[N]** the owner's singing notes of 2026-12-06
(PracticingSinging.md 6 keeps them by topic); **[L]** the literature (section 6); **[D]** derived by me from the others,
for the owner to confirm. Status: **built**, **part** (built in part), **open**.

## 0. The landscape of singing

What singing is, broadly, before what pajupilli's singer should be. Each item is a region the requirements may have
to cover, or decide not to.

**Traditions and styles** (267 of them with five techniques each: SingingStyles.md; the techniques in 113 clusters: SingingTechniques.md; per style, ornaments, vibrato and breathing in SingingOrnaments.md, SingingVibrato.md, SingingBreathing.md, and a 23-aspect voice profile in SingingVoiceProfiles.md; reviews of it all by anthropologists, composers and a sound engineer in SingingAnthropology.md, SingingComposerReview.md and SingingEngineerReview.md)
- **Western art music.**
  - The eras: Renaissance polyphony; Baroque (recitative, aria, da capo, oratorio); Classical (opera seria and buffa,
    Singspiel); Romantic (bel canto, Verdi, Wagner, verismo); the 20th and 21st centuries (Sprechstimme, extended
    techniques).
  - The genres: opera, oratorio, Lied, mélodie, art song in other languages, sacred music, choral music.
- **Jazz:** the crooner and the ballad, swing, bebop and scat, vocalese, Latin and bossa nova.
- **Popular music:** pop lead and backing, rock, metal (screams, grit), R&B, soul and gospel (riffs, runs, belting),
  country (twang, the cry break), musical theatre (belt, legit, mix), the singer-songwriter's intimate voice, rap and
  its melodic edges.
- **Folk music:** ballad singing, work songs, lullabies; Nordic (kulning, joik), Alpine yodel, Bulgarian and Balkan
  open-throat singing, Celtic sean-nós, flamenco cante.
- **Other art traditions:**
  - Hindustani and Carnatic (gamak, meend, aakaar);
  - Arabic and Turkish maqam (pajupilli plays maqam pieces: tuning, ornaments);
  - Persian avaz;
  - Chinese opera (the syllable's head, belly and tail);
  - Japanese min'yō, enka, the art song (kakyoku; not yet among the 267 styles);
  - Mongolian and Tuvan overtone singing and kargyraa;
  - Sardinian cantu a tenore;
  - Georgian polyphony.
- **Sacred chant:** Gregorian, Byzantine, cantorial; recitation on one pitch.

**Roles**
- The soloist.
- The duet partner.
- The harmony or backing singer: blends, matches the lead's vowels and timbre, cut-offs together.
- The choir: one section of many, blended, divisi.
- The narrator: recitative, parlando, Sprechgesang.
- The voice as an instrument: vocalise, scat, humming, ooh-aah pads.
- Call and response.

**The instrument**
- The voice types and Fächer: profondo to coloratura, lyric to dramatic, countertenor; children's and boys' voices; the
  ageing voice.
- The registers: fry, chest (M1), head and falsetto (M2), whistle (M3), and the mix between them.
- The breath (appoggio), the folds (closure, mass), the larynx (height), the tract (formants, the singer's formant,
  twang, nasality).

**Expression**
- The dynamics: pppp to ffff; messa di voce, subito, hairpins.
- The phrase: the line, the goal, emphasis, rubato.
- The vibrato: its rate, extent and onset, by style; straight tone.
- The ornaments: trill, turn, mordent, appoggiatura, cadenza, melisma, runs, gamak, kobushi, the cry, the sob.
- The colour: chiaroscuro, covered, breathy, pressed, twang, nasal.
- The onset and the release: glottal, breathy, simultaneous, the fry onset; the fall-off.
- Portamento, scoop and fall, blue notes.
- Word painting and rhetoric: prima le parole.

**The words** (each language's own considerations: SingerLanguages.md, 100 languages)
- The languages and their lyric diction: Italian, German, French, Latin both ways, English, Russian, Spanish, Hindi,
  Japanese, Mandarin, and so on.
- Tone languages, where melody and lexical tone meet.
- Vowel modification with pitch; intelligibility against beauty.
- Text-setting: syllabic or melismatic; the stressed syllable on the strong beat.

**The ensemble and the setting**
- With a piano: the Lied's equal partner.
- With an orchestra: a conductor, projection over the pit.
- With a band: a microphone, a monitor, a compressor; the pocket.
- A cappella: tuning by ear, just intervals.
- The space: an unamplified hall, a church, a studio, close microphones (proximity, breath detail).

**The listener**
- The general listener: believability, emotion, intelligibility.
- The expert: technique, style, vibrato, resonance.
- The singer's own ear: bone conduction, which they correct for by recording themselves.

pajupilli's singer today covers part of this: a lead voice in jazz, ballad, bebop, folk and pop, the classical eras
from a score, five languages, harmony singers and duets; the choir separately. Round 2 decides which regions are in
scope, in what order, and which are not.

## 1. Goals

1. **A singer a listener believes.** No moment where the voice gives itself away as a machine: no flat dynamics, no
   mechanical phrasing, no lifeless or wobbling vibrato, no unintelligible words. [O 2026-12-06, the dynamics "more
   or less the same"; the Fauré piano "like a machine"]
2. **Musical, not only correct.** The singer interprets: emphasis, line, the goal of each phrase, in the style of the
   piece and with the director's reading of it. [O 2026-12-06, the equation's request]
3. **From physics.** The voice is puhuja's physical folds and tract. Loudness, colour, register and diction come out of
   the model's controls, not painted on after it. [D, as the project's other instruments; REQUIREMENTS.md 1.1]
4. **The ear decides.** Measurements guide, and the owner's listening judges. A measure never overrules a heard
   verdict. [O 2026-11-22, ear over metrics]
5. **Success lives in subtlety.** Every small effect considered and made the best it can be. [O, CLAUDE.md]

## 2. Requirements: round 1 candidates

Drawn from section 0, the owner's words and the notes. Candidates: round 2 crystallizes them, merges, splits and
drops, and decides the scope by region of section 0.

### 2.1 Sound of the voice

- **S1 Dynamics.** The marks from pppp to ffff are distinct and ordered: about 37 dB from ppp to fff in the middle of
  the voice, narrowing at its top and bottom, as a voice range profile does. [O 2026-12-06; L: up to 45 dB pp-ff in
  singers] Measured at the source: the voice before any compressor, on-axis at a stated distance (or as radiated
  power). **Open**: measured 11 dB with the singer's own 2 : 1 compressor, 24-28 dB without it (PracticingSinging.md
  1, remeasured 2026-12-06); three marks equal at the soft end without it too. After a style's chain (a pop or rock
  compressor leaves 3-8 dB) the marks must stay distinct by colour at matched loudness (E2).
- **S2 Louder is brighter.** Loudness changes the colour, not only the level. The upper partials (2-4 kHz) rise faster
  than the level, through the folds' closure and speed, the jaw and the singer's formant. [O 2026-12-06 "the right
  operation of the vocal coords and larynx, as well as the resonant spaces"; L] **Open.**
- **S3 The pp carries.** In the classical styles a pp is focused and closed, not breathy. In pop it may breathe on
  purpose. [N; D] **Open.**
- **S4 Ring.** A singer's formant (energy near 2.5-3.2 kHz) on every vowel in the classical styles; twang in
  contemporary ones. [N; L: the 2-4 kHz power ratio was a key factor in expert scores] **Part** (front and tall high
  notes; no epilaryngeal control).
- **S5 Vowel unity.** One resonant space across the vowels, the ring kept on i e a o u, the colour even through a
  scale. [N] **Part**: practised trims per vowel and key, src/singer_data.h.
- **S6 Register unity.** No break across the passaggio unless asked for (a yodel, a pop flip). The vowels migrate toward
  "ah" up high, gradually. [O 2026-11-26/27, the migration; N] **Built** (migration, tall, front).
- **S7 A clean source.** No buzz, roughness, clicks or noise between the harmonics, except breath meant as such.
  [N; L: roughness and tension are what untrained listeners hear first] **Part**: not measured.
- **S8 The voice fits the part.** The voice the score names, the clef's octave, a song cycle for a man.
  [O 2026-12-06 "winterreise is a baritone song"] **Built** (a list of cycles; 1270 of 1462 Lieder name no voice).

### 2.2 Pitch

- **P1 Intonation.** Centred notes, tuned to what is heard, no sag at pp, no climb at ff. Just against sustained
  voices, drones and a cappella (with a limit on drift from the starting pitch); close to the keyboard against a piano
  or organ (a just third beats against the piano's own); to the mode and the drone in modal traditions, where some
  degrees differ going up and down; equal temperament in a cappella pop. [composers' review 2026-12-06]
  [N; L: intonation is central for teachers] **Part**: tuning by ear built; the pitch's dependence on the level is
  not practised.
- **P2 Arrivals.** Into a leap with no scoop, landing on the pitch; descending leaps not flat. Portamento only as a
  style's choice (bel canto, pop scoops, jazz grace notes from below). [N] **Part**: practised intervals.
- **P3 Vibrato as music.** Its placement: a long note's vibrato half way where exposed, earlier or none under shimmer,
  less in an accompaniment, an urge when it has been held back, saved for a higher note to come. Sometimes 2 or 2.5
  beats straight, then a bloom. The rate wanders in a duet (4 %) and the singers meet loosely (pull 0.5).
  [O 2026-12-01; O 2026-12-06] **Built** (straight starts awaiting the ear).
- **P4 Vibrato by style.** Continuous in Romantic, narrow in Classical, an ornament in Baroque, at the tail in jazz and
  pop. [N] **Part**: styles set depth and delay; no ornament-vibrato in Baroque.

### 2.3 Phrasing

- **F1 Continuity.** Nothing restarts at a note boundary: the level, the emphasis and the vibrato carry from where they
  were. [O 2026-12-06] **Open** (SingingODE.md).
- **F2 The part's focus.** One curve per part, from the director: the phrase rises to its goal, and the line, the
  vibrato, the emphasis and the timing lean toward it. [O 2026-12-06 "focus one curve by part"] **Open.**
- **F3 Hairpins as lines.** A crescendo or diminuendo is a smooth line toward the next mark or the phrase's goal, not
  velocity steps. [O 2026-12-06 hairpins in the floating rooms; volume lines] **Part**: the director's line exists, the
  singer's own motion through it does not.
- **F4 Emphasis.** The stressed syllable, the accent and the beat lean the whole voice (breath, closure, consonant),
  briefly. The light words are light. [O 2026-12-06; N] **Part**: weights and the breath's push.
- **F5 Long notes shaped.** A long note expands over a busy band and eases slightly over a quiet one. It does not
  decrescendo while its vibrato is coming in, and crescendos into a rise. A solo's last note holds, with vibrato.
  [O 2026-11-28/30] **Part** (the singer's development; not checked against these rules).
- **F6 Messa di voce.** pp straight to f with the vibrato at the peak and back, without a jump. [N] **Open.**
- **F7 Consistency.** The same reading every time for the same music, and similar phrases sung alike. Two verses
  differ by what their words and their place in the form ask (Gute Nacht's verse in major; a da capo's return
  ornamented; a jazz second chorus freer; in sean-nós, tarab or Carnatic sangati variation is the art itself, planned
  and growing through the piece), with a seeded variation as the smallest term. [O 2026-12-06; composers' review]
  **Part.**
- **F8 Ornaments.** Turns, trills, mordents, appoggiaturas, the da capo's ornaments in Baroque, cadenzas at Classical
  fermatas: written ones sung, improvised ones by style. [O 2026-12-06; N] **Part**: written ones read from the score;
  the singer's own turn on long scat notes.
- **F9 Timing.** In jazz behind the beat or ahead by the tempo. In the classical styles with the pianist: rubato
  agreed, not each on its own. [N; O 2026-12-03, microtiming agreement] **Part**.

### 2.4 Words

- **W1 Intelligible.** The words can be followed by a listener who knows the language. [D; the Whisper check of
  2026-12-06 heard fragments only] **Open**, the largest gap after S1.
- **W2 Diction by language.**
  - **German:** long and short vowels, ü ö, the two schwas, ich- and ach-sounds, the r by its place, glottal onsets,
    final devoicing.
  - **French:** nasals, the mute e sung, liaison.
  - **Italian:** doppie, tapped and rolled r, pure vowels, elision.
  - **Latin:** Italianate, or Germanic for Bach to Brahms.
  - **English:** diphthongs held on the first vowel.

  [N] **Part** (src/lyrics.cc; missing: ich/ach, nasal vowels, glottal onsets, liaison, doppie, Germanic Latin).
- **W3 Balanced end consonants.** The vowel holds the note and the consonant lands on the cut-off. Unvoiced plosives
  are light; voiced ones keep their voicing. Nasals and liquids are pitched. No consonant louder than its vowels.
  [O 2026-12-06; N] **Part** (coda timing only).
- **W4 Legato across words.** Consonants linked to the next syllable ("swee-tdreams"); in German, words kept apart by a
  glottal onset where the language does it. [N] **Open.**

### 2.5 Breath

- **B1 Breaths where the music allows.** At rests and phrase ends; inside a phrase at a final t, k, p or d: the
  air out through the release, then a fast fill with the belly dropped and the mouth open. Catch breaths after other
  consonants. [O 2026-12-06] **Open.**
- **B2 The air is finite.** A phrase spends air by its level and length, and the breath plan never runs it out. A long
  line is possible by the plosive breaths, not by an endless lung. [O 2026-12-06; N appoggio] **Open.**
- **B3 Breaths heard as a singer's.** Quiet, low, timed, never a gasp in a classical song. Planned like the trumpet's
  approved breaths. [D; O 2026-12-02 trumpet breath "is good"] **Open.**

### 2.6 Style and setting

- **Y1 The style from the piece.** Baroque, Classical, Romantic (from the composer's era for a score), jazz, ballad,
  bebop, folk, pop, rock. Each a different path through the same controls (PracticingSinging.md 6). [O; N] **Part.**
- **Y2 The director leads.** The director's reading drives the singer: cues, lines, focus. A chamber song or a band's
  singer shapes their own line within it; an orchestral piece's singer follows the conductor more.
  [O 2026-12-04 conductor; O 2026-12-06] **Part.**
- **Y3 The room.** The lead singer in a pop piece floats in a larger room than the band, twice the hall when slow.
  Lieder are in the hall. [O 2026-12-01/06] **Built.**
- **Y4 Balance with the accompaniment.** The voice is in front, never covered and never sticking out. [D] **Part**:
  not measured on the songs.

### 2.7 Engineering

- **E1 Determinism.** Every random source on Rng (src/rng.h, src/puhuja/rng.h) with its own stream in src/streams.h,
  no seeds shared. [O, CLAUDE.md] **Built.**
- **E2 puhuja's copy.** Every change in src/puhuja recorded with its motivation in src/puhuja/CHANGES.md. Knob syncs from
  puhuja continue (the last from 75a1fac). [O] **Built.**
- **E3 Tests.** Each requirement that can be measured has a check in tools/test.py (lead_singer, musicxml and more). A
  heard approval is recorded and protected by a test. [D] **Part.**
- **E4 Cost.** A song renders in a few times its length on this machine, so listening rounds stay quick. [D] **Part**:
  Gute Nacht's 6 minutes take about 8.
- **E5 The old singer is the history.** No knob to bring it back; a before/after renders the commit before.
  [O 2026-12-06] **Agreed.**

### 2.8 The registers and the named techniques

Each technique is a way through the voice's controls, a requirement on what the model can do, and a choice a style
or the director makes. [N: "12 distinct named vocal techniques"; L for the physiology]
- **T1 Messa di voce:** one pitch from pp to f and back, without a change of pitch or timbre (F6).
- **T2 Falsetto:** the thin, ligamentous edges of the folds; light, flute-like, a little breathy. In pop and
  countertenors a register of its own; a deliberate flip as an expressive break.
- **T3 Voix mixte (the mix):** the chest's weight blended with the head's stretch, no audible break across the
  passaggio.
- **T4 Voix sombrée (covered tone):** a lowered larynx and rounded open vowels at the top: dark and full, from Duprez's
  chest high C on.
- **T5 Twang:** the aryepiglottic narrowing; brassy, 2.5-4 kHz, loud for little effort.
- **T6 Appoggio:** the ribs held open and the pressure steady through the phrase (B2, S1).
- **T7 Sotto voce:** a hushed half-voice that keeps its focus and diction.
- **T8 Yodel:** quick flips between chest and falsetto over wide intervals, the break kept.
- **T9 Overtone singing (khoomei, sygyt):** one harmonic isolated and amplified above a drone by the tongue, lips and
  pharynx: two pitches at once.
- **T10 Vocal fry:** the folds loose and slow (20-70 Hz), popping; as an onset in pop.
- **T11 Fry scream, false-fold distortion:** the ventricular folds or compressed fry over a clean, supported note; grit
  in rock and metal.
- **T12 Subharmonic (Strohbass, kargyraa):** the false folds at half the true folds' frequency, an octave below.
- **T13 Belting** [N]: the chest's weight carried high. The closed phase long, F1 tuned to 2f0 (a megaphone tract:
  the pharynx narrow, the mouth wide), twang, the larynx at or a little above speech height. Open vowels, closed ones
  opened at the top (i toward ɪ, u toward ʊ). High pressure, low flow.
- **T14 The cry and the sob:** the thyroid cartilage tilted; verismo's sob, pop's cry, country's break.
- **T15 Registers as a whole:** M1 (chest), M2 (head, falsetto), M3 (whistle), the mix. Where each voice changes register,
  and how each style treats the change.

Status: the model has the folds' mass by pitch and a creak control. None of the techniques is built as such.

### 2.9 Styles in detail [N]

- **Y5 Jazz time feel:**
  - Behind the beat (laid back: Holiday, Sinatra, Baker) or ahead (urgency: bebop, up-tempo swing).
  - Swing eighths by tempo: wide at slow and medium tempos, straightening when fast.
  - The pocket: knowing the subdivision exactly and placing against it.
- **Y6 Jazz accents:** the and-of-2 and of 4 accented; the on-beat eighth ghosted (softer, half swallowed); a downbeat
  anticipated by an eighth.
- **Y7 Speech-driven phrasing:** the function words compressed, the loaded words stretched across beats. Consonants
  as percussion in jazz: a final t snapped on 4, a hummed n as a cut-off.
- **Y8 Scat:** the voice as a horn, with horn articulations (doo, bah, dit, dat, dn, slurs, fall-offs), rhythmic
  motifs, call and response, space. **Built** in part (the scat syllables, the plucked-bass voice).
- **Y9 Sinatra's way** (the crooner):
  - Long phrases through the punctuation; sneak breaths after a consonant or an unstressed word, never before an
    important word.
  - Rhythmic elasticity; one or two notes of the melody altered at most; a grace-note scoop from below.
  - Parlando on a single word.
  - A warm speech-level chest-mix; straight tone with the vibrato only at a long ending's tail.
  - Crisp consonants on subdivisions; a close microphone and no push.
- **Y10 Baroque:**
  - A straight-tone core, with the vibrato as an ornament (a long note's climax, a dissonance, a word).
  - Bright, forward, light; speech-like recitative; messa di voce.
  - Word painting: runs on water, leaps on cruel, sighs on weeping.
  - Coloratura with clean glottal articulation; the da capo's A' ornamented (appoggiaturas, trills, turns, divisions).
  - National styles: Italian florid, French agréments (port de voix, tremblement), German counterpoint with
    obbligato instruments.
  - A = 415 Hz (French 392); just thirds against the meantone or well-tempered keyboard.
- **Y11 Classical:**
  - Balance and poise; pure, focused tone; a narrow, unobtrusive vibrato; an agile legato.
  - Natural speech stress, patter in buffa.
  - Psychological shading inside an aria.
  - Written-out melodies with added appoggiaturas at phrase ends; short cadenzas at fermatas.
  - Head-dominant resonance over a small orchestra; blend in sacred works.
- **Y12 Romantic:**
  - Continuous vibrato; chiaroscuro (squillo at 2.8-3.2 kHz with a lowered larynx); voix sombrée at the top.
  - Bel canto: seamless legato and expressive portamento. Verdi: concentrated legato and declamation. Wagner: stamina
    and weight. Verismo: sobs, speech-like outbursts, chest low, soaring climaxes.
  - The Fach: lyric, spinto, dramatic, Heldentenor.
  - The Lied and the mélodie: the piano an equal partner, less volume and more colour, nuanced diction (S8, Y2).
- **Y13 Pop lead:**
  - A speech-level mix or belt; the microphone played (close for intimacy, back for belts).
  - Effects as punctuation: a fry onset, breathy tone, cry, riffs and runs (pentatonic, blues; from gospel and R&B).
  - Locked to the drums and bass: syncopation, anticipations, percussive consonants.
- **Y14 Pop backing:**
  - The lead's timbre, vibrato (often straight) and vowel shapes matched exactly.
  - Entrances and cut-offs together within milliseconds, like a horn section or a pad.
  - Under the lead in the mix, backing off on high harmony notes.
  - A smooth mix or light head voice for the high stacked harmonies.
- **Y15 The pop compressor chain:**
  - The voice's 30-40 dB range evened for the mix.
  - Hand levelling first: clip gain phrase by phrase; fader automation after the compressors. These do most of the
    levelling.
  - Serial compression: a fast peak catcher (FET, 2-4 dB, attack about 0.1-3 ms) then a smooth leveler (opto, 3-6
    dB; its slow attack, 15-40 ms, lets a consonant's transient through). Ratios 3:1-6:1. Release 40-100 ms for
    groove, 150-300 ms for ballads. [corrected by the engineers' review 2026-12-06: the 15-40 ms attack was given to
    the peak stage]
  - A de-esser. Breath intakes lowered, removed or kept as groove by the editor, not by the singer.
  - All of it on the vocal channel, before the reverb sends, in the styles that use it (E1); never on the classical,
    chant or field styles.
- **Y16 Rock:**
  - A chest-dominant mix or belt high (G4-C5 men, C5-G5 women); twang to cut through guitars.
  - Grit from the false folds over a clean note; flips into falsetto for contrast.
  - High pressure and low flow; a close dynamic microphone (proximity on low notes, back on high belts).
  - Subgenres: blues rock (cries, wide vibrato at the ends), arena rock (near-operatic support and squillo), grunge
    (dark, urgent, quiet verse and loud chorus), punk (speech-level shout).
- **Y17 The other traditions of section 0** (gospel, country, musical theatre, folk, world, chant): each to be described
  by round 2's world-music specialist, and in the languages document (SingerLanguages.md) by its language.

### 2.10 Diction across languages [N]

- **W5 The stages a singer learns a text in:**
  - spoken slowly with pure vowels;
  - chanted on one pitch (recto tono);
  - sung on the vowels alone;
  - the consonants put back.

  For the model, a check that each stage's version is intelligible and that the sung version keeps the spoken
  stress.
- **W6 IPA as the interface.** The text reaches the voice as phonemes in IPA terms: the vowel's quality and length, the
  consonant's place and voicing. puhuja's phoneme set grows toward what the languages need (SingerLanguages.md lists
  the missing sounds per language).
- **W7 Every language its own.** Its rhythm (stress-, syllable- or mora-timed), vowels, consonants, tone or pitch accent,
  and what its singers care about most. Up to 100 languages: SingerLanguages.md.
- **W8 Tone languages:**
  - The melody and the lexical tone meet. In classical Chinese art song the melody follows the tones; in Cantopop
    the tones constrain the melody; in Mandopop the melody overrides them and the consonants carry the meaning.
  - Chinese opera splits a syllable into head, belly and tail.
  - The singer needs to know which way a style goes.
- **W9 Sung examples as test material.** The owner gave two Mandarin songs with pinyin, IPA and diction notes:
  "Yuèliàng Dàibiǎo Wǒ de Xīn" (the moon represents my heart) and "Wǒ Zhù Chángjiāng Tóu" (I live at the source of the
  Yangtze). Both are test texts for Mandarin diction: the three sibilant rows, the apical vowels, the
  aspiration contrast, -n against -ng, the belly vowel held for 90 % of a compound vowel.

### 2.11 Pitch and intervals in detail [N]

- **P5 Audiation:** the target heard before it is sung. For the model, the pitch's preparation: the folds' tension set
  before the onset, so a note starts on its pitch, not searching for it.
- **P6 Harmonic anchoring:** an interval heard inside the chord (the singer's tuning by what it hears does this).
- **P7 No reaching:** for a leap up, the jaw drops and the tongue releases forward; for a leap down, the support is held
  (or it goes flat). The vowel of the upper note is prepared on the lower one. No scoop: the note is landed on.
- **P8 Just intervals against a drone or sustained voices:** the major third 14 cents under equal temperament, the
  minor third 16 over; the beating gone, a combination tone heard. Not against a fixed-pitch keyboard (P1). **Built** in part (the singer tunes to what it hears).
- **P9 Scales as tests:**
  - the patterns: 5-note, octave arpeggio, octave scale, 9-note, descending;
  - legato and staccato;
  - an even timbre from the bottom to the top, no loudness growth with the pitch.

  Measurable, and the practice's material.

### 2.12 The harmonic tone [N]

- **HT1 Periodicity:** symmetric, balanced closure (flow phonation); no leak (hiss above 4 kHz) and no pressing (jitter,
  harsh partials).
- **HT2 Semi-occluded onsets** (straw, lip trill, [β]): the back-pressure regularises the folds. For the model, a test
  of whether such an onset steadies a note's start.
- **HT3 Formants on harmonics:**
  - F1 on f0 at a soprano's top, on 2f0 in the middle and chest;
  - the singer's formant cluster (F3-F5 at 2.5-3.2 kHz) from a lowered larynx and a narrow epilarynx;
  - aggiustamento as the pitch rises.
- **HT4 Straight-tone calibration:** the tone right without vibrato first; the vibrato must not hide an unsteady pitch.

### 2.13 The practice and its tools [N]

- **X1 A practice like a singer's:**
  - a warm-up on semi-occluded sounds;
  - registration and vowel tuning across the break;
  - a repertoire in small loops: the words stripped first, the text spoken in rhythm, the setup fixed rather than
    the note;
  - a fixed phrase three times, then on;
  - recordings listened to (the singer's own ear lies: bone conduction).

  For the model: the practice renders, measures, chooses and moves on. It never grinds one note.
- **X2 The spectrogram as the shared picture.** A tool that draws a rendering as the owner's notes set it up:
  - narrowband (2048-4096 points) for the harmonics;
  - wideband (256-512) for the formants;
  - a linear axis 0-5 kHz, a floor at -60 to -70 dB.

  Its drills are the practice's checks:
  - the F2 sweep lighting harmonics 3-8 in turn;
  - the 2.8 kHz band lit on all five vowels;
  - the 2f0 stripe flaring on the top notes of a scale;
  - the gaps between the harmonics black (no leak).

  **Open.**
- **X3 Listening rounds:** each pair names the instrument, the change and the seconds; the files as mpv command lines.
  [O, standing rules] **Built.**

### 2.13a The passaggio on the spectrogram [N, 2026-12-06]

The register change is a contest between the folds' harmonics, which rise with the pitch, and the tract's formants,
which stay put. A break shows on a narrowband spectrogram before or as it is heard. The setup:
- 2048 points at 48 kHz;
- a linear axis from 0 to 4.5 kHz, so f0, 2f0 and 3f0 are large and the 2.5-3.2 kHz ring zone is still in view;
- for a real singer, a fixed microphone distance, 15-20 cm off axis.

- **PG1 No 2f0 crossover drop.** On an open [ɑ], F1 is near 700-800 Hz. When 2f0 rises past F1 (about F#4 for tenors
  and baritones, F#5 for sopranos), its stripe must not lose its brightness suddenly. The total energy stays
  continuous across the notes of a scale through the crossing.
- **PG2 No upper-harmonic blackout.** Entering the head mix, the partials above 1.5 kHz must not vanish at once,
  leaving only f0 and 2f0. That is an unsupported falsetto flip, allowed only where a style asks for it (T2, T8).
- **PG3 No snow between the stripes.** Pulling the chest up without modifying the vowel shows as jagged upper harmonics
  (2.5-4 kHz) and noise between the stripes: too much pressure and squeeze. Measured as the floor between the
  harmonics against the harmonics, per note of a scale (HT1, S7).
- **PG4 No stair step.** The harmonics curve up as continuous, parallel arcs, with no vertical kink, gap or doubled
  line where the folds lose their phase lock.
- **PG5 The drills as the practice's checks** (X2):
  - **The F1 bridge (aggiustamento):** a slow 1-2-3-4-5 from a minor third under the passaggio on [ɑ], shading to [ɔ]
    and [o] on degrees 3-5. f0 brightens as F1 comes down to meet it, with no dark gap where 2f0 crosses 750 Hz.
  - **SOVT to vowel:** an octave glide 1-8-1, first on a lip trill or a straw, then on [u] or [o] with the same
    smoothness. Zero kinks in the lowest three stripes at the turn. With a kink: 20 % softer, and the vowel's
    modification begun a whole step lower.
  - **The 2.8 kHz anchor across the flip:** an arpeggio 5-3-1-3-5-8 on a bright, slightly nasal [ŋ] or "nay" with
    the epilarynx's twang. Two or three crisp stripes stay lit in the 2.5-3.2 kHz band from the lowest note to the
    octave: a connected head mix, not a hollow falsetto.

For the model: every one of these is a measure on a rendered scale, and a requirement on the controls. F1 tracking
needs the vowel's shading (built: migration and tall). The anchor needs the epilaryngeal twang (open). The phase lock
and the snow need the folds' register transition (open).

### 2.14 Bel canto and the microphone: twelve contrasts [N]

The notes set twelve aesthetics side by side. The singer's style chooses a side for each:
1. the singer as the only amplifier, or the microphone's proximity;
2. a low, steady larynx, or a speech-aligned one rising with energy;
3. pure vowels with aggiustamento, or speech-like ones with accents and diphthongs;
4. continuous vibrato, or straight tone with vibrato as a tail ornament;
5. complete closure (breathiness a flaw), or breathy phonation for intimacy;
6. registers unified, or breaks used for emotion;
7. brisk, un-aspirated consonants, or percussive ones, glottal stops, fry onsets;
8. the singer's own dynamics, or a narrower range evened by distance and compression;
9. the pitch centred with only controlled portamento, or scoops, blue notes and fall-offs;
10. on the pulse with an ensemble's rubato, or locked into a syncopated pocket ahead or behind;
11. a balanced chiaroscuro, or timbral extremes (whisper, fry, falsetto, twang, grit);
12. an expansive poised stance, or one that colours the voice by posture.

- **Y18** Each of the singer's styles is a setting of these twelve. Round 2 fills the table.

### 2.15 Cultural notes [anthropologists' review, 2026-12-06; SingingAnthropology.md]

Background, not gates. The owner, 2026-12-06: "I am a single person doing this as a hobby -- I must remain
unworried about accidentally making a caricature of someone to be able to enjoy my hobby and to be able to make
progress." So no tiers, consent processes or outside judges. Taken from the review are only the points that make the
singer more accurate and more capable:
- **C1 Accent is its own control.** An accent or dialect is an explicit choice, not something a style switches on by
  itself. This is also better design: the style and the accent vary independently.
- **C2 Any voice may sing any role.** No technique is tied to a sex. The traditions' cross-gender roles exist (the
  jingju dan, pansori sung by women today).
- **C3 Living traditions.** A style is described as it is sung now, with its history, not as frozen.
- **C4 Facts first.** The review's factual corrections (SingingAnthropology.md, "Errors found") go into the per-style
  documents in round 2.
- **C5 The traditions' own terms,** where the review gives them (vuelie, jeli, assouf, Aka).

### 2.16 The score and the singer's licence [composers' review, 2026-12-06; SingingComposerReview.md]

Three composers' reviews found the requirements describe the voice and the styles but hardly ever say "when the score
writes X, the singer does Y". Their candidates, gathered:
- **K1 Licence by style and passage.** Four levels, set per style and switched within a piece:
  - **0, as written:** Lied, mélodie, chant, chorale, Wagner, Pärt, legit musical theatre;
  - **1, conventions only:** recitative appoggiaturas, the Baroque cadential trill, the Classical lead-in and cadenza
    at a fermata;
  - **2, expected variation:** the da capo's return, a cabaletta's repeat, later stanzas, a jazz second chorus;
  - **3, improvised:** cantorial singing, gospel, scat, maqam and raga improvisation.

  Per layer: time, pitch inflection, ornament, paraphrase, additions to the form, additions to the text. F8's
  "improvised ones by style" becomes this.
- **K2 A "never adds" list per style,** checked as tests: no portamento in Fauré, no vibrato in Pärt or a barbershop
  tag, no ornament in a chorale, no sob in a Lied, no added top note where the style does not have one (H24).
- **K3 The score contract.** Every mark a composer writes reaches the singer and is honoured:
  - breath marks as the composer's breath; caesuras as stopped time;
  - expression words in Italian, German, French and English: sotto voce, mezza voce, parlando, senza vibrato, con
    portamento, colla voce, a piacere, morendo, subito, dolce, and their equivalents;
  - ritenuto (at once) apart from ritardando (gradual);
  - glissando lines, Sprechstimme noteheads, ossia notes (the singer's choice), fermata kinds;
  - chord symbols, and the accompaniment's chord at every sung note;
  - lead-sheet style words ("Swing", "Freely", "Rubato", "Vamp and fade").

  **Open in the readers** (found 2026-12-06, code after the design): src/musicxml.cc reads breath marks and caesuras
  only as portato (line 820), reads only cresc./dim./rit./rall./accel./a tempo among the words, lets "rit" catch
  ritenuto, and skips `<harmony>`; src/midifile.cc takes lyrics only from lyric events (type 5, line 383), so a .kar
  file's lyrics in text events (type 1) are lost.
- **K4 How performed is the file?** A MIDI file taken from a record already carries scoops (pitch bend), laid-back
  timing and runs. The singer reads how much is there (onsets off the grid, bends, notes per syllable, short graces)
  and lowers its licence to match (H26).
- **K5 The setting leads the stress.** In composed music the setting's stress (metre, length, the pitch peak) outranks
  the dictionary's. Leaning on the dissonance and releasing into the resolution; no release at a deceptive cadence;
  the appoggiatura's weight on its first note. The vowel on the beat, the consonant before it (classical styles).
- **K6 A reading layer above the phrasing equation, and jumps in it.** The reading decides where each phrase goes,
  how long a fermata is and who leads in time (the singer in colla voce and recitative, the conductor elsewhere). The
  equation takes written discontinuities as jumps (subito p, fp, sfz, caesura), not as smoothed ramps (H27), and has a
  per-note agogic term besides its slow lean.
- **K7 Style changes inside a piece:** recitative, aria and chorale in a Passion; dialogue, melodrama and song in a
  Singspiel; spoken verse and sung refrain in a chanson. Vibrato, breathing, strictness and who leads switch there.
- **K8 Landing points.** Free between the structural points, exact on them (under 30 ms): the jazz catch-up at a
  phrase's end, khayal's sam, the gamelan singer's seleh, salsa's clave, flamenco's compás, the Arabic qafla.
- **K9 Ensemble couplings:** shared breaths, cut-offs and final consonants; the dissonant part brought forward; the
  backing vocals as a section (one fall, straight tags); call and response (the lead breathes while the chorus answers,
  the call may overlap the answer's end).
- **K10 Endings, cadenzas, fermatas and recitative** have their own requirements: a cadenza over the cadential 6/4, a
  recitative's speech rhythm under the written one, a written pp morendo ending kept (Celeste Aida).
- **K11 Characters in one part** (Erlkönig's four voices): colour, register and pace per character.
- **K12 Tessitura chooses the voice,** where the part mostly lies and not only its range; transposing is normal.
- **K13 The words' weight per style:** heaviest in art song, recitative, music theatre and chanson.
- **K14 Tone languages:** read whether the melody follows the tones, and land ornaments on each syllable's pitch.
- **K15 Modal oscillations are not vibrato:** andolan, kampita, kobushi, tahrir, ʻiʻi, the powwow pulse, each with its
  own rules; a continuous vibrato is wrong on those notes.
- **K16 Repairs:** a verse whose syllables do not match the notes is fitted (melisma or split notes), and improvisation
  only where the file leaves room.

### 2.17 The voice at the microphone and the chain [engineers' review, 2026-12-06; SingingEngineerReview.md]

- **E1 The chain's order:** the close microphone, then the vocal channel (high-pass, EQ, compression, de-esser,
  optional pitch correction), then the reverb and delay sends. Per style family (SingingEngineerReview.md gives
  ranges for about 14 families); none on the classical, chant and field styles. The singer's own 2 : 1 compressor
  (src/jazzsinger.cc:2303) is on every style today and in front of the hall: it moves to the pop and jazz channels.
  The breath level approved by ear was set through it, so it is re-heard when moved.
- **E2 Dynamics after the chain.** The marks stay distinct at matched loudness by colour (air against belt, register,
  consonant force, closeness): a check per style family, making S2 testable.
- **E3 An absolute level:** the voice calibrated in SPL at a distance, so compressors and noise floors act as on a
  real singer.
- **E4 The near field:** a microphone model with pattern, distance and angle; proximity effect (a cardioid at 5 cm about
  +15 dB at 100 Hz, at 30 cm about +2.6 dB); level by distance; working the microphone (crooning, gospel, R&B, enka,
  trot, Umm Kulthum).
- **E5 The voice's directivity** by frequency, and turning by the phrase, for the lead voice too (it exists for synth
  leads and the choir).
- **E6 Plosives as air:** a "p" into a close microphone is a puff, not sound; the singer outputs it for a pop filter to
  act on.
- **E7 Sibilants with a real spectrum above 5 kHz,** for de-essers and air EQ (W3).
- **E8 Separate parts:** breath, sibilance and mouth noise at realistic levels, as their own channel, and a dry mono 48
  kHz vocal stem with a tag file, so editing and real plug-ins can work on it.
- **E9 Pitch correction, three settings by style and era,** each with measurable pitch statistics:
  - **none:** classical, jazz, folk, every microtonal or just-tuned tradition;
  - **transparent:** in the singer's own pitch control; vibrato kept at 70-100 % of its depth, scoops kept;
  - **hard tune:** an audio stage after the singer (transitions under 10 ms, staircase falls, warble where wide
    vibrato crosses a scale midpoint, glitches at breaks, breaths and fry untuned); the singer sings for the tuner.

  Correction aims at the pitch meant (just thirds, maqam, blue notes), never the 12-tone grid.
- **E10 Doubles are second performances,** with their own timing, pitch and trimmed sibilants on their own stream in
  src/streams.h; ADT apart.
- **E11 The folds' fry and grit belong to the singer;** saturation, telephone EQ, slapback and vocoders to the chain, as
  style presets.
- **E12 Balance and wetness measurable:** the voice against the band, the direct-to-reverberant ratio of the singer's
  room, so it never pushes the voice back.

## 3. What matters in singing: the aesthetics

From the owner's notes, the five pillars that "listeners and pedagogues consistently recognize" [N]:
1. ease and freedom;
2. tonal integration and acoustic balance (warmth and ring, register unity, vowel equalization);
3. intonation and harmonic awareness;
4. phrasing, breath architecture and line (direction, silent breaths, dynamic shading);
5. textual intelligibility and expressive honesty.

What studies of listeners add [L]:
- **Expert judges reward vibrato, resonance and expressiveness.** In a 2025 study of operatic competition scores,
  vibrato and the 2-4 kHz power ratio were key factors in the score [L1]. In a 2026 one, the judges' scores followed
  vibrato, resonance and expressiveness, while timbre, diction and intonation showed no clear link [L2]. A faster
  vibrato in men lowered the score; a wider one in women raised it [L2].
- **Teachers name vocal quality, intonation and musicality** as the most important (Watts et al. 2003, cited in [L1]).
  An intonation error is a defect anyone notices, so it is hygiene: it costs when wrong more than it earns when right
  [D].
- **Untrained listeners hear roughness and tension first** [L3].
- **Preference is perceptual, not acoustic** [L4]: what listeners make of a feature counts, not the measurement. So the
  ear decides (goal 4).
- **In synthesized singing, unnaturalness comes from:**
  - the phonemes' timing [L5];
  - the pitch contour and the vibrato's modelling (a model without its own vibrato lost where vibrato was prominent)
    [L6];
  - a foreign accent and poor intelligibility [L7].

What follows for pajupilli [D]:
- **Expression and the line** (F1-F5, S1-S2, P3) is what a listener values most and what a synthesizer most often lacks.
  It carries the most weight.
- **Ring and resonance** (S4) is valued by every expert panel and cheap for the ear to notice.
- **Words** (W1-W3) are the point of a song: a Lied without intelligible words is not a Lied. And a foreign accent is
  one of the named sources of unnaturalness.
- **Intonation and a clean source** (P1, S7) are hygiene. They must not fail, but do not lead the work while they hold.

## 4. Hazard analysis

A hazard here is a way the singer can fail the listener. Each is scored:
- **S, severity** (1-5): how much it spoils the music when heard (5: the song is ruined, the listener stops believing);
- **O, occurrence** (1-5): how often it happens now, from the measurements and renders of 2026-12-06;
- **D, detection** (1-5): how hard it is to catch before the owner hears it (1: a test catches it; 5: only the ear).

The risk is S x O x D (an FMEA's risk priority number). Then the aesthetic weight of section 3 (x1.5 for expression
and line, ring, words; x1 for hygiene and the rest) gives the priority.

| # | hazard | effect on the listener | S | O | D | risk | weight | priority | requirements |
|---|---|---|---|---|---|---|---|---|---|
| H1 | flat expression: the same voice everywhere, the focus ignored | "a machine singing notes": no direction, no goal | 4 | 4 | 5 | 80 | 1.5 | **120** | F2, F4, F5, Y2 |
| H2 | discontinuity: each note restarts its level, weight, vibrato | a mechanical, note-by-note line | 4 | 4 | 4 | 64 | 1.5 | **96** | F1, F3 |
| H3 | unintelligible words | the song's text lost; a foreign accent | 5 | 4 | 3 | 60 | 1.5 | **90** | W1, W2 |
| H4 | flat dynamics: pp and ff alike | no drama, the composer's marks lost | 4 | 5 | 2 | 40 | 1.5 | **60** | S1, S2, S3 |
| H5 | vibrato wrong: uniform, too wide or fast, a mechanical onset | wobble or a machine's regularity | 4 | 3 | 3 | 36 | 1.5 | **54** | P3, P4 |
| H6 | no ring: the voice dull or covered by the piano | not a trained singer's voice; balance lost | 3 | 3 | 3 | 27 | 1.5 | **41** | S4, S5, Y4 |
| H7 | breathing: none, in the wrong place, or a gasp | an endless or a breathless singer | 3 | 4 | 3 | 36 | 1 | **36** | B1-B3 |
| H8 | the rubato not agreed with the pianist | the voice and the piano apart | 4 | 3 | 3 | 36 | 1 | **36** | F9, Y2 |
| H9 | wrong diction: ich-sound, nasals, glottal onsets, doppie | the language heard as foreign | 3 | 4 | 3 | 36 | 1 | **36** | W2 |
| H10 | consonants out of balance: spikes, swallowed ends, a voiced end unvoiced | spitting or mumbling | 3 | 4 | 2 | 24 | 1.5 | **36** | W3, W4 |
| H11 | a source defect: buzz, roughness, clicks, noise between the harmonics | a broken voice, at once | 5 | 2 | 3 | 30 | 1 | **30** | S7 |
| H12 | a style mismatch: scat habits in a Lied, operatic weight in jazz, a pop run in a raga, a scoop that turns one Cantonese word into another, vibrato in a barbershop tag | wrong for the music, as a wrong note is | 4 | 3 | 3 | 36 | 1 | **36** | Y1, P4, K1 |
| H24 | over-interpretation: every phrase swelled, rubato everywhere, scoops, sobs, added vibrato, added top notes, an ornament in a chorale, portamento in Fauré, vibrato in Pärt | the composer's music buried; worse than flatness to a composer | 4 | 4 | 3 | 48 | 1.5 | **72** | K1, K2 |
| H25 | a score mark ignored or misread: a breath mark as portato, a caesura not stopping time, sotto voce or senza vibrato unread, ritenuto as a slow ritardando | the composer's instruction lost | 4 | 4 | 2 | 32 | 1 | **32** | K3 |
| H26 | ornamenting twice: a performed MIDI file (scoops in its pitch bend, laid-back timing, runs) decorated again | a parody of the original | 3 | 3 | 3 | 27 | 1 | **27** | K4 |
| H27 | the phrasing equation smoothing what is written abrupt: a subito p sung as an early diminuendo, an fp or sfz rounded off | the composer's surprise lost | 3 | 4 | 2 | 24 | 1 | **24** | K6 |
| H13 | the wrong voice for the part | a voice the score or the setting does not ask for (a soprano for a part written for a baritone, when no transposed reading was chosen; women's recordings of Winterreise, Ludwig, Fassbaender, Coote, show the cycle is not a man's alone) | 4 | 3 | 2 | 24 | 1 | **24** | S8 |
| H14 | an intonation error: a sour note, a sag at pp, a climb at ff | sour; noticed by anyone | 5 | 2 | 2 | 20 | 1 | **20** | P1, P2 |
| H15 | a regression of something approved (duet vibratos, harmony lines, the pass-2 knobs) | a loss the owner heard as good | 4 | 2 | 2 | 16 | 1 | **16** | E3 |
| H16 | inconsistency: two verses or two runs differ at random | an unsettled interpretation | 2 | 2 | 4 | 16 | 1 | **16** | F7, E1 |
| H17 | slow renders | fewer listening rounds | 2 | 3 | 1 | 6 | 1 | **6** | E4 |
| H18 | a style's own technique missing: no belt or grit in rock, no twang in country, no falsetto flip in pop, no straight tone in Baroque | the style heard as an imitation | 3 | 4 | 3 | 36 | 1 | **36** | T1-T15, Y5-Y18 |
| H19 | a language's sounds missing (nasal vowels, [ç x], retroflexes, clicks, ejectives, tones) | a foreign accent; words changed in meaning | 4 | 4 | 3 | 48 | 1.5 | **72** | W2, W6-W8, SingerLanguages.md |
| H20 | the tone of a tone language ignored, or the melody bent against the style's habit | unintelligible or wrong for the style | 4 | 3 | 3 | 36 | 1.5 | **54** | W8 |
| H21 | the backing singers not matched to the lead (vowels, vibrato, cut-offs) | a choir of soloists, smeared chords | 3 | 3 | 3 | 27 | 1 | **27** | Y14 |
| H22 | the pop voice uncompressed in a dense mix (or the classical voice compressed) | lost in the band, or flattened | 3 | 3 | 2 | 18 | 1 | **18** | Y15, S1 |
| H23 | a register break or a hollow flip across the passaggio on a scale (PG1-PG4) | a crack, a yell or a sudden thin voice | 4 | 3 | 2 | 24 | 1.5 | **36** | PG1-PG5, S6 |

Notes on the scores:
- **H1 and H2 are the hardest to detect.** They are about how the music goes, which no single measure shows.
  Their mitigation therefore includes making them measurable (section 5).
- **H3: the Whisper check is a weak judge of singing,** so its D is 3, not 2. A better one would be intelligibility
  per word on the singer's renders against a spoken puhuja reading of the same text.
- **H4 is easy to measure** (D 2) and is fully known (O 5). It ranks after H1-H3 only because those are worse
  when heard and harder to catch. It is also the cheapest to start: the mapping alone gives the steps.

## 5. Priorities

From the priorities and from what each fix depends on:

1. **The expressive core: H1, H2, H4.** The equation (SingingODE.md) with the part's focus from the director, the
   line's continuity and the dynamics' physics (PracticingSinging.md). One piece of work: the line's state is what
   the dynamics move, and the focus is what drives the line. Make H1 and H2 measurable first:
   - the level's and the vibrato's continuity at note boundaries (jumps against a floor);
   - the correlation of the line with the part's focus curve;
   - the spread of the levels across a song against its marks.
2. **The words: H3, H9, H10, H19, H20.** Diction per language (W2), consonant balance (W3), legato across words (W4). Measured by
   an intelligibility check per word.
3. **Vibrato, ring and the passaggio: H5, H6, H23.** The vibrato's rate and extent by voice and style against the singing literature;
   the singer's formant by the epilaryngeal control (a new puhuja control, shared with item 1's dynamics).
4. **Breath and timing with the pianist: H7, H8.**
5. **The rest, held as hygiene with tests: H11-H17.** Each gets a check in tools/test.py where it can (E3).

## 6. The team of experts for round 2 (a proposal)

On the better model, each expert reads this document, the owner's notes (PracticingSinging.md 6), the singer's code
and its renders. Each returns requirements for their aspect: crystallized, measurable where possible, ranked by the
hazards they prevent.
1. **A voice scientist:** the physiology and acoustics. Breath, folds, registers, the tract, the singer's formant,
   loudness and colour. What the model must be able to do.
2. **A classical vocal coach:** Lied, opera, oratorio; the eras' styles; legato, messa di voce, vibrato, ornaments.
3. **A popular and jazz vocal producer:** lead and backing, microphone, compressor, belt, mix, riffs, the pocket,
   phrasing behind the beat.
4. **A lyric diction coach:** the languages, consonants, intelligibility; IPA as the interface.
5. **A conductor and collaborative pianist:** the singer with the director and the accompaniment. Focus, rubato,
   breathing together, balance.
6. **A singing-synthesis researcher:** what makes synthetic singing sound unnatural, how to measure it, and listening-test
   design.
7. **A specialist in the traditions outside the Western ones:** the traditions themselves, and what pajupilli should take from them (the
   maqam, gamak, kobushi) or leave out.
8. **A listener's advocate (perception):** what a general listener notices first, and what the aesthetics (section 3)
   imply for the priorities.

Their reports go into this document as round 2, with the hazards (section 4) re-scored on what they find.

## 7. Open questions for the owner

1. Are the weights right? Expression and line, ring and words x1.5, the rest x1. Or should the words weigh most in a
   Lied?
2. Is H4 (the dynamics) to go first on its own, as the quickest audible gain, or wait for the equation (item 1 as one
   piece)?
3. Are there requirements missing? Things heard as wrong in the renders so far that are not in section 2.

## 8. Sources

- [L1] Frontiers in Psychology 2025, expert scores of trained female singers (vibrato, the 2-4 kHz power ratio):
  https://www.frontiersin.org/articles/10.3389/fpsyg.2025.1568982/full
- [L2] Keio University, 2026, a classical vocal competition's scores (Journal of Voice):
  https://www.keio.ac.jp/en/org/kgri/news/20261104-02/
- [L3] Untrained listeners describing voices (roughness, tension), 2022: https://link.springer.com/10.1007/s12144-022-02734-7
- [L4] Bruder et al. 2024, singing preferences perceptual, not acoustic: https://pure.mpg.de/pubman/item/item_3588032_1/component/file_3588033/Bruder_2024_PerceptualButNot.pdf ;
  Scientific Reports 2024: https://dx.doi.org/10.1038/s41598-024-58924-9
- [L5] Frame-level singing synthesis, the phonemes' timing and naturalness: https://arxiv.org/pdf/2301.02262
- [L6] Singing synthesis with attention: a model without its own vibrato lost where vibrato was prominent:
  https://arxiv.org/pdf/1912.05881
- [L7] Rapping-singing synthesis: a non-native accent sounded more artificial: https://arxiv.org/pdf/2111.09146
- Vibrato's measured and perceived features, operatic singing: https://pubmed.ncbi.nlm.nih.gov/15193655/ ; typical rate
  4-7 Hz, extent about a semitone: https://pmc.ncbi.nlm.nih.gov/articles/PMC9510150
