# Flamenco cante and Portuguese fado: what the singer needs (2026-12-08)

Notes for src/sing_iberia.cc/.h (the manner) and src/lyrics_andaluz.cc/.h (the diction). What was built and
measured is in SingerDesign.md 17.

## Cante

**The palos and their time.** A palo is a form: its compás (the cycle of counts and accents), its mode, its
character. Two families matter to the singer's clock:

- *a compás* (bound): the soleá, the alegrías and the bulerías share a cycle of twelve counts with the accents on
  3, 6, 8, 10 and 12 (the bulerías fast, often felt from 12); the seguiriya has twelve counts grouped
  2+2+3+3+2 (five uneven beats); tangos and tientos are in four. The voice does not sing on the guitar's counts:
  a tercio (a sung line) begins late or early, stretches over the cycle, and *closes* with the compás, the last
  stressed syllable or the end of its melisma on the closing accent, the 10 of the soleá. The guitar answers with
  its falseta or its remate after it.
- *libre* (free): fandangos naturales, the malagueña, the granaína, the taranta and the other cantes de Levante;
  the tonás, the martinete, the debla and the saeta are sung without guitar. No beat: the long syllables are
  spun out, the short ones run together, the guitar waits and answers between the tercios.

**The mode.** The "modo flamenco" is the Phrygian mode with a major tonic chord: E - F - G(#) - A - B - C - D
(por arriba, on E; por medio, on A). The cadence that names it is the Andalusian one, Am - G - F - E, the voice's
line coming down A - G - F - E. The guitar plays G# in its E chord; the voice sings G natural on the way down and
G# on the way up or into the tonic chord. Measurements of recorded cante (the COFLA group's work on a cappella
tonás and deblas; Donnier's transcriptions) find that the sung degrees do not sit on the tempered pitches: the
second degree is often high and moving (it slides through the note towards the tonic's leading tone from above),
the third lies between the minor and the major, and intonation in general is "unstable" by the measure of
tempered music, which listeners of the style hear as its expression (the microtones are described as an
inheritance shared with the Arab-Andalusian and the Gypsy singing). Built here as small fixed offsets on the way
down (the second +25 cents and sinking 20 through the note, the minor third +35, a sung major third -20), by
knob; the true practice varies by singer, palo and line and should be learnt from recordings.

**Melisma.** The core of the style. A syllable (most of all the "ay", the stressed syllable of a line, and the
last stressed syllable before the cadence) is drawn out over many notes, and the notes move *by step* within a
small compass (a fourth to a sixth for a whole tercio): turns round one note (the upper neighbour, the note, the
lower, the note), and falls to the cadence that come down in terraces, each step touched again from the one
above before the next (A, G-A-G, F-G-F, E). The ornament notes are short (some 80 to 180 ms) and each is
*articulated from the glottis*: not a smooth slur as in bel canto coloratura and not aspirated as an "ha-ha", but
a small pulse of the breath with the folds pressing at each note, which gives the melisma its grain.

**The quejío.** The lament a cante begins with (the temple, the "ay"): a tuning of the voice to the guitar and
the opening of the feeling. A long "ay" that starts strong and straight on a high note and then breaks into
melisma, sinking to the cadence. Often the salida's "ay" is longer than the first tercio.

**The tone (voz).** The praised voices are rough and tense: the *voz afillá* (hoarse, after El Fillo), the *voz
redonda*, the *voz natural*; sung high in the chest register with high breath pressure and pressed folds, the
larynx at speech height or raised, much of the sound in the 2-4 kHz band, with noise and period-to-period
irregularity (the rajo). No continuous vibrato: the tone is straight, and a held note ends in a slow, wide wobble
(nearer a slow trill than an operatic vibrato), if anything. Built with what the voice model has: the folds'
adduction, the breath pressure, the larynx at speech height. **Missing: roughness itself** (subharmonics, jitter
and shimmer of pressed, irregular folds; the rajo): the fold model has no control for it. Open.

**The words (Andalusian diction).** The cante is sung in Andalusian Spanish, often written so in the letras
("cantao", "to", "na", "pa", "mare"). The regular traits: the s that closes a syllable is breathed or lost and
the vowel before it opens ([lɔh ˈniɲɔ]; in eastern Andalusia the opening marks the plural); a word's last d and
the d of -ado, -ada, -ido are lost; seseo (or ceceo, by town); l before a consonant becomes r ("arma" for
alma, "er" for el); a word's last r and l are lost ("mujé", "queré"); ch is softened to [ʃ] (Seville, Cádiz); j is
a breathed [h]; ll and y are one sound; a last n is velar. Singers add vowels and syllables to fill the music
("ayayay", "leré", the tarabilla of the alegrías): not built.

**Not built:** the jaleo (the calls of the others), the palmas, the singer's own choice of letras and the repeats
of lines within a tercio, the tercios' traditional melodic models by palo and by style (the soleá de Alcalá, de
Triana ...), the macho's change of mode, the guitar's playing (rasgueo, the remate after the voice's close), the
seguiriya's uneven beats as landing points.

## Fado

**Two traditions.** *Lisbon fado*: the fadista (most famously Amália Rodrigues) with the guitarra portuguesa (a
twelve-string cittern that plays the counter-melodies and the trills) and the viola (the classical guitar, which
keeps the bass and the chords in strict time). The traditional fados (fado menor, fado corrido, fado mouraria)
are harmonic and rhythmic schemes on which the singer sets a quatrain or a longer poem and *styles* its melody
anew each time; the fado menor goes i - V7 - V7 - i in a slow duple time. *Coimbra fado* is the students' and the
graduates': men only, tenors and baritones in academic dress, a more lyrical and even bel canto line, the
guitarra tuned a tone lower, serenades; its voice is nearer the Romantic school already in the singer.

**Estilar.** The accompaniment is strict; the voice is free *inside the bar*: a stressed syllable is held past
its written length and the syllables after it are hurried so that the bar's end (or the next strong beat) is met
together. This is the fado's rubato: stolen time paid back within the bar, against a steady bass.

**Voltinhas.** Small turns: a mordent on a stressed syllable, a turn of three or four quick notes before the
cadence note, a short fall-and-return in the middle of a held note. They are the singer's own and change from
verse to verse; a good fadista "gives the turn" (dar a volta) where the word asks for it.

**The long note.** Held straight, then a vibrato that comes in late and is quick and intense (Amália's some 6 to
7 Hz, wide), with a swell to the note's last third; the last note of a fado is held and cut off cleanly (no
fade), the guitars closing with their two chords after it.

**Attack and dynamics.** Stressed syllables are often reached from below (a short slide of about a semitone).
A phrase begins half spoken, almost whispered, and grows to its peak; the contrast between the two is a mark of
the style (and of saudade). The last phrase is slowed.

**The words.** European Portuguese: the closed and reduced unstressed vowels ([ɨ], [ɐ], [u]), the [ʃ] and [ʒ] of
a closing s, the dark l, the uvular rr: all in the reader (src/lyrics_iberian.cc).

**Not built:** the guitarra portuguesa itself and its counter-melodies and trills (the score's guitar plays what
is written), the fado corrido's faster styling, the verse-to-verse variation of the melody (each verse is
ornamented anew by the draws, but the written notes are kept), Coimbra's own manner (it falls to the score's
school unless `PJ_SINGER_IBERIA=fado`), the sob and the breaks of the voice.

## Sources

- Manuel de Falla, "El cante jondo (canto primitivo andaluz)", 1922 (the modes, the enharmonic inflections, the
  compass of a sixth, the repeated note, the ornament as an expansion of the word).
- Antonio Machado y Álvarez ("Demófilo"), Colección de cantes flamencos, 1881 (the letras; "Fui piedra y perdí mi
  centro" is a traditional soleá).
- Hipólito Rossy, Teoría del cante jondo, 1966; Lola Fernández, Teoría musical del flamenco, 2004 (the modo
  flamenco, the Andalusian cadence, the compás of each palo).
- The COFLA project (Mora, Gómez, Gómez, Escobar-Borrego, Díaz-Báñez), "Characterization and melodic similarity of
  a cappella flamenco cantes", ISMIR 2010, and their later papers on the tonás: intonation off the tempered
  scale, ornament by step, short ornament notes.
- Philippe Donnier's transcriptions of cante (the microtonal inflections written down).
- Rui Vieira Nery, Para uma história do fado, 2004; Salwa Castelo-Branco (ed.), Enciclopédia da música em Portugal
  no século XX (fado; estilar; the traditional fados; Coimbra).
- Lila Ellen Gray, Fado Resounding, 2013 (the voltinha and "styling" as the fadistas speak of them).
- Recordings: Manuel Torre, La Niña de los Peines, Antonio Mairena, Camarón de la Isla, Fosforito; Amália
  Rodrigues, Alfredo Marceneiro, Carlos do Carmo; for Coimbra: Edmundo Bettencourt, José Afonso.

The numbers in the build (the ornament notes' lengths, the offsets in cents, the vibrato's rate and where it
begins, the rubato's size) are first settings from these descriptions and from memory of the recordings; none was
measured from a recording here. They are knobs; the owner's ear and measurements of recordings should set them.
