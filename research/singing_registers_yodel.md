# The registers as mechanisms, the flip, and the Alpine yodel

2026-12-08. What was built is in SingerDesign.md section 17 step 6, src/sing_registers.h and src/puhuja/CHANGES.md
(two entries of this date). This note holds what the work rests on, what the fold model turned out to do, and the
measurements. The sources are cited from memory and were not read again today; the numbers taken from them are
priors, the measurements are the model's own.

## 1. What the registers are

- **Laryngeal mechanisms.** Roubeau, Henrich and Castellengo (2009, "Laryngeal vibratory mechanisms: the notion of
  vocal register revisited") name four: M0 (fry), M1 (chest, modal: the whole thick fold swings, the vocalis muscle
  works, the lower and upper lips of the fold move out of phase and the contact is deep), M2 (falsetto and head:
  the vocalis lets go, the fold is thin and stretched, only its edge and ligament swing, the contact is brief or
  missing), M3 (whistle). A register in a singer's sense is a mechanism with a resonance strategy on top.
- **The closed (or open) quotient.** Henrich, d'Alessandro, Doval and Castellengo (2005, "Glottal open quotient in
  singing", JASA 117): in M1 the open quotient goes from about 0.8 soft to 0.3-0.5 loud, tied to the level; in M2
  it is 0.5 to 0.95 and follows the pitch more than the level. Sundberg, Titze and Scherer (1993): the closed
  quotient of trained men's loud singing saturates near 0.6. Women's chest voice closes for a shorter share.
- **Source spectrum.** A longer closed phase and a steeper closing (a larger maximum flow declination rate) give a
  flatter source: from pp to ff a classical voice gains several dB an octave of tilt. A falsetto's flow is close
  to a raised sine: the fundamental 15 to 25 dB over the second harmonic, often with a steady leak.
- **The flip.** Švec, Schutte and Miller (1999, "On pitch jumps between chest and falsetto registers in voice"):
  an abrupt change between M1 and M2 at one tension comes with a pitch jump (up into falsetto, down out of it),
  from a semitone to an octave, within a few cycles; the change is hysteretic: going up it happens at a higher
  pitch than coming down. Trained classical voices hide it by thinning gradually (the mix, the covered top);
  yodel, country, pop and many folk styles show it.
- **By voice and style.** A classical soprano sings her upper range in M2 with full closure (head voice); a
  countertenor sings in M2 throughout; classical men stay in M1 to the top (a thinned, covered M1); folk and
  popular falsetto is lighter and lets air through.

## 2. The Alpine yodel

- **What it is.** Singing on syllables without meaning in which chest and falsetto notes alternate over wide
  intervals (sixths, sevenths, octaves, and the triad's leaps), the change of register made audible: no glide, a
  clean break (German "Kehlkopfschlag", the larynx's beat). Swiss Jodel and Naturjodel (the Appenzell Zäuerli and
  Rugguusseli, the Muotathal Juuz, the Toggenburg Johle), Austrian Jodler and Juchzer (the shout), the Bavarian.
- **The vowel convention.** Chest notes on open vowels (a, o: "jo", "ho", "hol", "lo"), falsetto notes on closed
  ones (i, u, ü: "di", "ri", "li", "ü", "lü"): "hol-di-ri-a", "jo-lo-di-ou", "hol-je-ho-lü-ü". The closed vowels'
  low first resonance suits the falsetto's strong fundamental, and the vowel change sharpens the timbre change
  at the flip. Consonants are light: j, h, l, d, r.
- **Kinds.** The Naturjodel: slow, free in time, often in several parts over a held drone (the "Gradhebe"), with
  no words at all. The Jodellied: a song in dialect with a yodelled refrain. The fast yodel on a Ländler, in 3/4,
  a broken-chord melody over tonic and dominant.
- **The scale.** Where the alphorn's and Büchel's natural scale is kept (Muotathal, Appenzell), the fourth is the
  alphorn-fa, the eleventh harmonic, 551 cents over the tonic: between F and F sharp in C; the seventh harmonic's
  low seventh (969 cents) also occurs. Elsewhere the intonation is that of the just triads.
- **Measured yodellers.** Echternach and Richter (2010, "Vocal perfection in yodelling: pitch stabilities and
  transition times", Logopedics Phoniatrics Vocology): the register transitions of trained yodellers are fast (of
  the order of tens of milliseconds) and the pitches either side are stable; the tract's shape changes with the
  register.
- **Elsewhere.** The American blue yodel of Jimmie Rodgers ("yo-de-lay-ee-hoo" as a tag after a blues stanza),
  the cowboy yodel; and the same mechanism in Georgian krimanchuli, the falsete of a ranchera, Hawaiian leo
  ki'eki'e and ha'i, the Aka's and Baka's yodelled polyphony (Wise 2007, "Yodel species: a typology of falsetto
  effects in popular music vocal styles"). Not built here beyond the control they would use.

## 3. What the string folds do (found)

The voice model's folds are two layers of 14 lanes with a wall spring, a string tension, a shear coupling between
the layers and a collision spring at the midline (src/puhuja/string.cc).

- The closed quotient was 0.31 to 0.35 at every pitch, level and voice. It is set by two things that nothing moved:
  (a) the contact's stiffness against the fold's own: a fold whose rest position is on the midline spends its time
  either side in the ratio of the two frequencies, and (b) the phase lag between the layers (the slit is shut from
  the first layer's meeting to the last one's parting).
- The rest gap is a few micrometres; scaling it (the singer's "adduct") does next to nothing.
- Pressing a layer past the midline stops the folds: a shut lower layer feels no lung pressure in this model (the
  pressure acts on the open channel's walls only). So a pressed voice cannot be made by pressing.
- Loosening the coupling of the layers (STRING_SHEAR 6.5 to 1.5-3) lengthens the closed phase to 0.40 and makes
  the closing 1.7 times as steep, with more sound from the same breath; looser than about 1 the folds lose
  amplitude. Softening the contact lengthens it too (to 0.43 alone, 0.48 with the coupling), but the closing is
  then gentle and the radiated 2-4 kHz falls 10 dB against the rest.
- Drawing both layers' lips 0.05 to 0.1 mm off the midline, parallel, gives a vibration that does not close or
  closes briefly: a near-sine flow with a leak. Drawing back one layer only (a convergent or divergent slit)
  stops the folds from starting; coupling the layers more stiffly delays the start by 0.6 s.
- The thin fold sings two to three semitones sharp of the thick at one tension; left to the pitch controller, a
  flip overshoots the way of the leap by one to three semitones for 50 to 80 ms. With the tension known 220
  cents lower in the thin mechanism a part of it is left (50 to 100 cents for 20 ms on a flip up).
- A leap between two sung vowels with no consonant was a glide of 250 ms: the voice model's pitch line runs
  between keyframes at 0.75 of one vowel and 0.25 of the next. The flip's vowels now stand to 12 ms from it.

## 4. Measurements (the dry voice and the folds' trace; tools and scores in the session's scratch directory)

Closed quotient: the share of the cycle with the glottal area under 2 % of its peak. H1-H2, H1-H4: the flow's
harmonics. NAQ: the flow's swing over its steepest fall times the period.

| a baritone's D3 | pp | p | mf | f | ff |
|---|---|---|---|---|---|
| closed quotient, as it was | 0.33 | 0.33 | 0.34 | 0.34 | 0.35 |
| closed quotient, PJ_SINGER_REGISTERS=1 | 0.31 | 0.31 | 0.38 | 0.41 | 0.44 |
| H1-H2 dB, as it was / with | 14.9 / 15.4 | 14.8 / 15.4 | 15.0 / 13.0 | 14.7 / 11.7 | 14.7 / 10.6 |
| H1-H4 dB, as it was / with | 31.2 / 33.0 | 30.0 / 31.0 | 27.9 / 24.9 | 26.2 / 21.3 | 25.0 / 18.5 |
| NAQ, as it was / with | 0.17 / 0.18 | 0.17 / 0.18 | 0.16 / 0.13 | 0.15 / 0.11 | 0.14 / 0.08 |
| level dB, as it was / with | -18.0 / -18.5 | -13.4 / -14.0 | -3.9 / -2.0 | -0.5 / 2.2 | 5.5 / 7.7 |

His A2: 0.32, 0.33, 0.40, 0.42, 0.45, the radiated 2-4 kHz against the rest at ff -3.5 dB (as it was -9.5); his A3:
0.23, 0.29, 0.38, 0.41, 0.44 (-10.4 for -13.0 at ff); a mezzo's E4: 0.32, 0.32, 0.37, 0.39, 0.42, H1-H2 13.8 ->
7.7 dB.

| held notes, mezzo forte | as it was | falsetto | head (thin, full squeeze) |
|---|---|---|---|
| tenor E4, closed quotient / H1-H2 / level | 0.37 / 10.1 / -5.8 dB | 0.00 / 16.8 / -11.8 | 0.36 / 9.8 / -2.1 |
| tenor A4 | 0.37 / 12.7 / -3.4 | 0.12 / 13.1 / -1.3 | 0.35 / 12.3 / -1.0 |
| tenor G4 ("li") | 0.34 / 14.6 / -8.8 | 0.00 / 22.7 / -14.0 | 0.35 / 15.2 / -5.4 |
| tenor C5 ("li") | 0.37 / 11.6 / -1.4 | 0.00 / 15.0 / -2.9 | 0.37 / 11.4 / 1.6 |
| mezzo D5 | 0.34 / 14.2 / -5.0 | 0.00 / 17.5 / -6.9 | 0.29 / 14.0 / -2.7 |
| mezzo G5 | 0.33 / 14.5 / -4.0 | 0.00 / 22.1 / -5.2 | 0.20 / 14.1 / -1.7 |

The falsetto's leak: 3 to 8 cm^3/s. A tenor's scale G3 to A4 and back, one "la" a note: as it was the closed
quotient 0.35 to 0.38; chest 0.38 to 0.43; falsetto 0.00 with 0.2 at G3 and A4, H1-H2 16 to 27 dB, and 6 to 10 dB
softer from C4 down and on F4; with the break kept: thick to D4, the flip up at E4, thin down to C4, the flip down
at B3 (the hysteresis a fourth). The pitch within 16 cents on every note in all four.

The yodel phrases (a tenor's in C, a mezzo's in G): the Ländler "Hol-di-ri-a ho, hol-di-ri-a ho, hol-di-ri-di-ri-di,
hol-di-ri-a ho, ho" has 8 flips in 22 notes, the Naturjodel "Jo-lo-di-ou, jo-lo-ü-ü-ü, hol-jo-di-ri-a ho, ho" 4 (the
mezzo's 5). Chest notes 0.40 to 0.44 closed, H1-H2 11 to 13 dB; falsetto notes 0.00 to 0.2, 15 to 24 dB. The notes
miss their pitch by 5 to 8 cents in the mean, 20 to 52 at worst (with the mechanism off 4 to 15 and 18 to 143).
A flip down with no consonant (the tenor's G4 to C4, "ri-a"): at G4 to 10 ms before the note, 5.8 semitones over
the new note at its beginning, on it 40 ms in; the closed quotient 0.00 -> 0.43 between 13 and 29 ms; the flow's
peak 80 -> 98 -> 35 cm^3/s. A flip up through a consonant (G3 to E4, "hol-di"): the voice comes back on the new
note 50 to 60 cents over it for 20 ms, 30 cents after 30 ms. With PJ_YODEL_NATURAL=1 and the tonic C the F4 is
sung 64 cents over the tempered F (51 asked).

## 5. Open

- The loud closed quotient stops at 0.45; a real pressed-to-flow axis needs lower lips that can be pressed, which
  needs the lung pressure on a shut lower layer in the fold model.
- The practised tables (dynamics, vowels, intonation) are the old folds'; the levels move by 2 to 3 dB with the
  squeeze, and a falsetto's level is uneven from key to key.
- The mix blends the two mechanisms' settings; whether that is heard as a mixed voice or only as a lighter chest
  is the ear's to say.
- The tract does nothing at a flip beyond the vowel written; yodellers also change the tract with the register.
- M0, M3, the crack as noise on the ridge, the blue yodel, a second yodeller and the drone are not built.
