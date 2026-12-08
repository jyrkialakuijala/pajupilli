# Singing manners of South and Latin America

2026-12-08. What the lead singer needs to know to sing Spanish and Portuguese words (src/lyrics_iberian.cc) in
the Americas' own ways, and what was built from it (src/sing_latam.cc/.h; SingerDesign.md 17, step 9). The
Iberian peninsula's manners (flamenco, fado) are another note's.

The common ground: none of these is the concert voice. All are microphone or open-air popular voices with the
larynx near speech height, the words first, and a vibrato that is a choice made note by note. What separates
them is mostly four things: how loud, where the syllables fall against the band's beat, which notes get a
vibrato (and how fast, how wide, from when), and what the pitch does between and into notes.

## Bossa nova

João Gilberto (Chega de saudade, 1958/59), Astrud Gilberto (Getz/Gilberto, 1964), Nara Leão.

- **Level and tone.** Sung at the level of speech, close to the microphone, with breath in the tone; the room
  hardly heard. The style was made in apartments (the story of Gilberto singing in a bathroom for its sound
  belongs here) and for the microphone: against the big samba-canção voices of the 1950s radio. The dynamics are
  narrow: no crescendo to a climax, no held climactic note.
- **Vibrato.** None on the notes; a slight one late in a long last note at most, and often not even there.
  Notes are sung straight and "small".
- **Time.** The mark of the style. The guitar keeps the pulse (the thumb's bass on the beats, the chord's
  syncopated figure), and the voice floats against it on purpose: a phrase begins late and catches up before
  its end, or is carried ahead and reaches the bar early, or lies behind throughout. Gilberto's delays are of
  the order of a sixteenth to an eighth note and are not random: the phrase as a whole is displaced, the
  syllables inside it keep their speech rhythm (canto falado: sung speech). The singer does not accent the
  bar.
- **Words.** Vowels pure and unmodified, consonants gentle; phrase ends simply let go.

Built: -9 dB against the default manner, 0.3 of its dynamic range; breath in the tone (the line's air row
0.35); the close microphone 8 dB nearer (so the direct voice keeps its place in the mix and the room is 8 to 9
dB less: close and dry); the larynx at the jazz school's speech height; no vibrato but a trace (0.3 of the
depth, from 0.65 of the note) on about half of the phrases' long last notes; the clock by the phrase: begun
late by 0.22 to 0.38 of a beat and home by 55 to 80 % of the phrase (45 % of the phrases), carried ahead by
0.14 to 0.28 of a beat at the phrase's end (30 %), behind throughout by 0.10 to 0.18 of a beat with the last
note nearly home (25 %); a long last note's length over a beat and a half halved; the release 0.22 s.

## Samba, MPB

Fuller voice than bossa, bright, joyful; the rhythm is in the words. The syllables sit on the sixteenths as the
tamborim and the shaker have them (EthnicBeats.md: the second sixteenth late, the third early, the fourth
pushed into the beat), the syncopated syllables are crisp and a little ahead; little vibrato, on long notes
only.

Built: -1.5 dB, 0.75 of the range, the folds a little pressed (brighter), speech-height larynx; the sixteenths
moved (+0.03, -0.025, -0.035 of a beat for the second, third, fourth); an off-beat syllable that leads into a
longer note or is held over the beat +1.5 dB; vibrato half depth from the middle of notes of 0.7 s or more.

## Bolero

Cuba to Mexico; the trío romántico (Los Panchos), Agustín Lara, Consuelo Velázquez's Bésame mucho (1940).

Warm, legato, romantic; sung behind the beat with a rubato that the guitars' steady figure makes audible; soft
beginnings; portamento between the notes of a phrase (more than a classical singer would allow); the vibrato
comes in on the long notes after a straight start.

Built: -3.5 dB, 0.8 of the range, a little air, the microphone 4 dB nearer; everything 0.05 to 0.10 of a beat
behind, the syllables after a strong beat later still and drawn onto the next (a mild fraseo); a phrase's first
note 1.5 dB under and often scooped from 80 cents below; portamento over the last 140 ms of a note on 45 % of
the steps of 2 to 9 semitones; vibrato from a third of the long notes.

## Ranchera (mariachi)

Jorge Negrete, Pedro Infante, Lola Beltrán, José Alfredo Jiménez; Cielito lindo (Quirino Mendoza, 1882).

The full chest voice over trumpets and violins, open air; long notes held with a wide vibrato and a swell;
the cry into a note (a sob from below) and the *quiebre*: the voice breaks upward at the end of a note, a
flip into falsete and back, the Mexican falsete of the huapango held as a note of its own.

Built: +2.5 dB, 1.2 of the range, the folds a little pressed; vibrato 1.35 of the depth from 15 % of every
note of 0.45 s or more; a swell of 2 to 3.5 dB on the notes of 0.8 s or more; higher notes louder (0.3 dB a
semitone over the phrase's middle); the cry: weighted long notes begun 180 cents under and home in 110 ms
(half of them); the break: the last 60 ms of a long note that falls or ends the phrase go up to the melody's
next step (30 %); the phrase's highest long note waited for (0.05 to 0.11 of a beat).
**Open:** the flip itself. The voice model has one register mechanism; the break is the pitch gesture alone,
with the chest voice's tone. A falsete needs a second fold setting (thin edges, less closure) to flip into.

## Tango canción

Carlos Gardel (d. 1935) with Alfredo Le Pera's words: Volver, El día que me quieras (both 1935).

- **Fraseo.** The accompaniment (guitars, or the orquesta's marcato in four) is strict, and the singer speaks
  the line against it: syllables are grouped unevenly, held back after a strong beat and hurried so that the
  stressed syllable arrives on the next strong beat; or hurried first and then waiting. A phrase often begins
  after its beat. The written rhythm is only the frame; no two phrases are displaced alike.
- **Drama.** Declamation: phrase against phrase in level and colour (dark and quiet, then bright and full);
  the stressed syllables on the strong beats are declaimed.
- **Pitch.** Portamento between the notes of a phrase, more often downward; the *arrastre* into a strong beat
  from below.
- **Vibrato.** Quick (Gardel's is fast, 6.5 to 7 Hz), on the phrases' last notes and held notes, not on the
  syllables in between.
- Rioplatense Spanish (ll and y as ʒ/ʃ, s aspirated before a consonant) is not built (the language's note): the
  general Latin American Spanish is sung.

Built: the level as the default's but 1.45 of the range; each phrase 1.5 to 4 dB over or under by turns (the
first one quiet), weighted syllables on strong beats +2 dB, off-beat ones -1 dB, higher notes louder; a long
last note swells 2 dB, a short one falls 2 dB; the clock: 60 % of the phrases late and hurried (a note at x of
the way between two strong beats is sung at x^gamma of it, gamma 0.62 to 0.8; the first note 0.05 to 0.28 of a
beat late), 25 % hurried and waiting (gamma 1.25 to 1.45), 15 % as written; the strong beats' notes on their
beats; portamento over the last 100 ms on 55 % of the falling steps and 35 % of the rising ones; arrastre from
120 cents under on a third of the weighted strong beats; vibrato 1.15 of the rate (6.7 Hz), 0.85 of the depth
on last notes from 20 % of the note, 0.6 on other notes of 0.7 s or more from 40 %.

## Andean: huayno and yaraví

Huayno (wayñu): the dance song of the Peruvian and Bolivian highlands, in two, the rhythm an eighth and two
sixteenths, the melodies pentatonic (la do re mi sol), sung in Quechua, Aymara and Spanish; Valicha (Miguel
Ángel Hurtado, Cusco), Ojos azules, Adiós pueblo de Ayacucho. The women's voice is high, bright and tight (a
narrow, pressed tone carried in the head, in the open air), straight or with a fast narrow vibrato. Its
ornaments: the voice's break upward at the end of a note before a lower one (a flick to the next step of the
scale), a grace from the note above, and the fall at a phrase's end. The yaraví (harawi) is the slow lament:
soft, free against its accompaniment, the phrase sinking to its end.

Built (huayno): +1 dB, the folds pressed (0.88 of their opening), the larynx 0.7 cm up; in time; half of the
inner notes straight, the others with 0.4 of the vibrato's depth at 1.22 of its rate (7.1 Hz); the break
upward to the melody's own next step over a note's last 55 ms before a lower note (40 %); a grace from the
step above (45 ms) on 30 % of the weighted notes; the fall to the step below over a phrase's last 130 ms
(75 %). The steps are the part's own pitch classes, so a pentatonic melody is ornamented pentatonically.
Built (yaraví): -4 dB, behind the beat, the phrase rising 1.5 dB to its middle and sinking 3 dB to its end, a
narrow vibrato, portamento downward, long falls at the phrases' ends.
**Not built:** Quechua words (three vowels a i u, lowered to e o beside q; plain, aspirated and ejective stops
p t ch k q; a regular spelling): the singer has no ejectives or uvular stop; the nearest sounds would be k for
q and plain stops with a short silence for the ejectives. A Quechua text is sung today as whatever language
the guess takes it for.

## How the band's Latin work meets the singer

- The Cuban son's lanes (Microtiming.md 4.1: bass early, maracas and güiro late) and the Brazilian percussion
  (EthnicBeats.md) move the band's parts; the singer's clock here moves only the singer against the written
  times, by the phrase, and never the strong-beat anchors of a tango or the beats of a samba, so the voice lies
  in those grooves and does not pull them.
- The samba's sixteenths are the same figure as the shaker's.

## Sources

- Ruy Castro, *Chega de saudade: a história e as histórias da bossa nova* (1990): the making of Gilberto's way.
- Walter Garcia, *Bim bom: a contradição sem conflitos de João Gilberto* (1999): the voice against the guitar,
  the delays and anticipations.
- Lorenzo Mammì, "João Gilberto e o projeto utópico da bossa nova" (1992): the sung speech.
- Simon Collier, *The Life, Music and Times of Carlos Gardel* (1986); Horacio Salgán, *Curso de tango* (2001):
  marcato, arrastre, fraseo.
- Raúl R. Romero, *Debating the Past: Music, Memory, and Identity in the Andes* (2001); Thomas Turino, *Moving
  Away from Silence* (1993): highland voices, huayno.
- Daniel Sheehy, *Mariachi Music in America* (2006): the ranchera voice, the falsete.
- The recordings themselves are the measure; none was measured here (no audio of them was used).
