# Ethnic beats: reading the right instrument from General MIDI

General MIDI has 47 drum keys (35 to 81), so a file often types a tradition's instrument on a neighbour's key. This note says what
may be meant, when pajupilli should change it, and when it must not. The first case built is the charrasca for *The Peanut
Vendor*'s triangle (`Charrasca.md`).

State: 2026-12-01. Marks: **[owner]**, **[M]** measured in the user's 309 files or our renders, **[web]** a source in section 7 (search
summaries read, not the books), **[memory]** general knowledge not checked, **[design]** our choice.

## 1. The rule

1. **The pattern tells more than the key.** A steady pattern on an accent instrument (triangle, cuica, castanets) often means a
   timekeeper: a shaker or a scraper. A few strokes at phrase ends are the instrument itself. **[design]**
2. **The style must be known:** a word in the file's name or texts, or several of the tradition's other instruments. The pattern alone
   is not enough: pop and jazz use a triangle as it is.
3. **The file's own instrument wins:** in bars where the file plays that tradition's instrument on its own key, nothing is replaced.
4. **Note the two-voice strokes:** open and muted, high and low, strong and soft become the stand-in's own two voices.
5. **The player's timing is kept.** A new instrument brings its strokes, not its own clock (the lanes: `Microtiming.md` 4).
6. **Never where the typed instrument is the tradition's own** (section 4).
7. **Off until heard.** It is a guess about the arranger; the owner's ear decides. A knob turns each back.

## 2. What General MIDI lacks

| Tradition | Typed on | Meant | Here |
|---|---|---|---|
| Brazil: bossa, samba | triangle, maracas, hi-hat | ganza, caxixi, pandeiro | shaker and caxixi; no pandeiro |
| Cumbia, porro (Colombia, Mexico) | guiro, triangle | guacharaca, charrasca | charrasca **[owner]** |
| Vallenato | guiro | guacharaca of cane; a metal guira has replaced it in modern vallenato **[web]** | the charrasca's cycle |
| Dominican merengue, bachata | guiro, hi-hat | guira, a metal scraper, with a tambora **[web]** | missing; merengue gets the charrasca's cycle, which is wrong |
| Cuba: son, guajira | guiro, maracas | guiro, maracas: no change | built; lanes `Microtiming.md` 4.1 |
| Afro-Cuban 6/8, abakua | cowbell, maracas, cuica, agogo | guataca (a hoe blade), shekere **[web]**, bata, ekon **[memory]** | bell; the rest missing |
| Arabic, Turkish | congas, bongos, tambourine | darbuka, riqq; bendir, davul **[memory]** | darbuka, riqq (`research/maqam.md`); no bendir, davul |
| Balkan, Greek | bass drum, toms | tapan: a heavy beater for the accents, a thin switch for the fast strokes **[web]** | missing |
| Flamenco | hand clap, castanets, congas | palmas claras (sharp) and sordas (cupped, lower) **[web]**; cajon **[memory]** | one kind of clap; no cajon |
| Irish | toms, bongos | bodhran, the hand behind moving its pitch **[memory]** | missing |
| North Indian | bongos, congas, taiko | tabla: the bending bayan, the ringing dayan **[memory]** | missing |
| West African | congas, cowbell, agogo | djembe; dunun: kenkeni on the pulse, sangban the rhythm, dununba deep and few, each with a bell **[web]** | missing |
| Andean | shaker, toms | bombo, chajchas (hooves) **[memory]** | missing |
| Forro, Cajun, batucada's triangle and surdo | their own keys | the same | keep (section 4) |

## 3. The patterns to look for

- **Samba, bossa:** a shaker's sixteenths, the first and fourth of each beat accented, the second and third softer and squeezed together
  **[web]**. MasterClass and Wikipedia name the cabasa's steady sixteenths in bossa **[web]**. In a file at "150" the pulse is written
  in eighths.
- **Cumbia:** "chu-chucu-chu" on the guacharaca, the fork up and down **[web]**: the charrasca's cycle of three is the owner's
  own recording of this kind of playing.
- **Merengue:** the guira on every beat, driving; the tambora's quintillo **[web]**.
- **Bembe:** the bell 2-2-1-2-2-2-1 in 12/8 **[web]**.
- **Buleria:** twelve beats, accents on 3, 6, 8, 10 and 12 **[web]**; contratiempo between the clappers.
- **Baiao:** the triangle on all sixteenths, the third accented **[web]** (one source); open and closed strokes are written.

## 4. Where the typed instrument must stay

- **Baiao, forro, xote, xaxado:** the triangle is the tradition's own, damped by the hand, with the zabumba. The Brazilian rule leaves
  files with those words alone.
- **Cajun, zydeco:** the triangle ('tit fer) and the frottoir **[memory]**. Not yet protected from the charrasca's six-kinds rule.
- **Samba's surdo, cuica and agogo** on their own keys, when the piece is a samba.
- **Jazz and pop triangles:** *Surrey medley* (856 strokes with a woodblock, presumably the horse), *Desire* (64 open strokes of 472), *Poinciana*
  (off-beats, 128) **[M]**.

## 5. The user's files

Triangle of 32 strokes or more in seven files **[M]**: Zingaro 1087, Surrey medley 856, Desire 472, The Peanut Vendor 453, Poinciana 128, We Will Meet
Again 57, Maids of Cadiz 41. Cuica and agogo only in *Manteca* (78/79: 198 strokes, 67/68: 112, soft, mostly on 2 and 4): what they
stand for cannot be told from the notes; not changed.

### 5.1 Zingaro (Jobim's *Retrato em branco e preto*)

- **[M]** No bass drum, no hi-hat: the drum part is triangle, claves and congas. The triangle's 637 open (velocity 71) and 450 muted (55)
  strokes are played in: 10 ms late, 15 ms spread. Its first bars have opens on 1, the and of 2, 3 and the and of 4, the bossa
  figure of the bass drum, with muted strokes on 2 and 4; later it runs in eighths.
- So it does two jobs, and a triangle is not excluded: no source found names the percussion of the song's recordings.
- **[owner]** (2026-12-01) The ganza liked with the piano alone, and gentler, perhaps better for ballads; the caxixi perhaps better in a
  richer texture that has something metallic already (ride, hi-hat, other ringing metal).
- **Built** (`PJ_BRAZIL_TRIANGLE`: 3, the default, by the piece; 0 as written, 1 ganza, 2 caxixi): the ganza, but the caxixi where half or more
  of the triangle's bars have two strokes of ringing metal (hi-hats, cymbals, tambourine, cowbell, agogo, bells, vibraphone, celesta, steel
  drums; not the triangle) and the piece is not a ballad (the director's: under 80 a minute as written). One of them for the whole piece.
  *Zingaro* gets the ganza; no file of the user's gets the caxixi. Where: a Brazilian word (bossa, samba, jobim, ipanema, gilberto, brazil,
  brasil, choro) and none of the north-east's; 32 strokes, two or more in 70 % of the bars; not in a bar with three strokes of maracas,
  cabasa or shaker of its own. 1074 strokes here, and 66 soft ones of the hand's way back where a beat's wait lies between two
  strokes. The stand-ins keep the triangle's times and velocities.

### 5.2 The caxixi (`-inst caxixi`, `src/shaker.cc`)

A closed basket with a gourd disc for a bottom: up and down against the gourd, high and sharp; turned, on the woven side, softer **[web]**.
Even keys are the gourd, odd ones the basket. 45 seeds in the shakers' 1-D simulation, which now knows its wall: the gourd's modes 2.7, 4.9 and
7.9 kHz, the basket's 1.5, 2.9 and 5.6 kHz with a longer contact. All numbers **[design]**: no recording was measured.
**[M]** centroid 3.9 to 4.6 kHz on the gourd, 2.6 to 3.2 on the basket; the basket 4 to 9 dB under the gourd at equal velocity. The whole song is
as loud with any of the three (-25.2 to -25.3 LUFS). Tests (2026-12-05) in `tools/test.py shakers`: the two sides' centres and levels, velocity, likeness.

## 6. Order of work

1. Done: *Zingaro*'s triangle, the ganza; the caxixi over metal to be confirmed by ear.
2. A guira for merengue, and merengue out of the charrasca's words.
3. Cajun and forro protected from the charrasca's rule.
4. *Manteca*'s cuica and agogo, by listening.
5. A pandeiro from the tambourine's head and the riqq's jingles; palmas in two voices; a tapan.

## 7. Sources

- Caxixi: en.wikipedia.org/wiki/Caxixi; kalango.com sambapedia.
- Guira, guacharaca: en.wikipedia.org/wiki/G%C3%BCira, /wiki/Guacharaca; latinomusiccafe.com (guiro, guira).
- Samba's sixteenths: Hello Simply, "How to Play Brazilian Rhythms"; bossa's cabasa: masterclass.com, Wikipedia "Bossa nova".
- Baiao: en.wikipedia.org "Baiao (music)", thatdrumblog.blogspot.com (2023-11).
- Bembe: Reverb, "The Afro-Cuban 6/8"; sunhou.se, "The Rhythmic Worlds of Bembe".
- Tapan: eefc.org "Tapan class orientation 2022"; en.wikipedia.org/wiki/Davul.
- Palmas, buleria: en.wikipedia.org/wiki/Palmas_(music); stephenjones.blog (2018).
- Dunun: en.wikipedia.org/wiki/Dunun.
