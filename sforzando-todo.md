# Sforzandi: what is done, what is left

The plan from Sforzando.md (the instruments' table and how pajupilli plays them), as of 2026-12-15. The test passage
is Beethoven's First, II, 3:30-3:52 (Lucarelli's file: a cut copy, `PJ_TEMPO_SCALE=1.368`, `-start_time 3:28`).

## Done

- **The conductor reads the sforzandi** from the file's expression (CC 11) and sets the weight, the era's character
  and the tutti balance (src/sforzando.cc). Parts whose level is played through the note (breath, bow) get the
  expression drawn again; parts played by the key get the key's lift. "after is better" (the owner, 2026-12-14).
- **Support at piano** (the breath, or the bow, follows only part of the ride's fall below the middle, and a gain
  gives the rest):
  - winds `PJ_LINE_SUPPORT` 0.6: "much better with support";
  - flute family `PJ_LINE_SUPPORT_FLUTE` 0.85, because with 0.6 the flute was "getting a lot more volume";
  - reeds (clarinets, saxophones, oboes, bassoons) `PJ_LINE_SUPPORT_REED` 0.5, at the owner's request;
  - bow `PJ_BOW_SUPPORT` 0.85.
- **The attack on time** (step 2): the ride's rise goes through a quick lag of its own (`PJ_LINE_RISE`, 0.01 s) and
  its fall through the body's (`PJ_LINE_BODY`, 0.05 s). The first sforzando's attack is +1-3 dB and its tail
  -2 dB, a sharper spike.
- **The strings' bite** (step 3, its first part): a bowed sforzando under the ride is struck martelé whatever its
  ridden velocity (`PJ_SFZ_BITE`). Its keys had landed eased in at 43-50.
- **Heard:** the bite and the reeds at 0.5 were "both good", "perhaps reed is the best" (the owner, 2026-12-15).
- **Pitch** (step 4): `tools/sfzpitch.py` measured eight instruments. From 120 ms on, all are within 3.5 cents of
  the plain line, so nothing needs correcting.
- **Struck and plucked** (step 5, its first part): the piano, the harp and the timpani already play a sforzando as
  the stroke alone. A guard (`PJ_SFZ_STROKE`) keeps any part whose note rings away from taking a gain envelope.

## Left

1. **The strings' release.**
   - After the bite, the weight comes off and the bow moves toward the fingerboard, so the colour falls as well as
     the level. Today only the level falls.
   - The cello's catch is earlier and heavier than the violin's, and lasts longer by the wave's length; the double
     bass's start is later.
   - The bite applies only to a new stroke on a string not yet bowing: a sforzando inside a slur, or on a string
     still sounding, gets none. Count how often that happens in the passage.
2. **The winds' release.**
   - After the spike, the embouchure relaxes with the falling air: the oboe's reed opens, and the clarinet's lip
     eases.
   - The low winds (bassoon, contrabassoon, bass clarinet) start later, by the reed's and the bore's response.
   - The piccolo's sforzando is jet speed, not volume, so it takes little support.
3. **Brass.**
   - Brass is still on its own path (`PJ_EXPR_PLAYED`, brass sections not ridden by the line).
   - Check that the horn's and the trumpet's sforzando follow the same quick rise, and give them the brass bite: the
     tongue's hard release, the lips' buzz overshooting.
4. **The drop after a struck or plucked sforzando, by the player's own means:**
   - a timpani roll falling back to pianissimo;
   - a hand stopping a drum or a cymbal;
   - the harp damped by the palm;
   - the piano's inner keys let go, or the pedal half-changed.

   This needs a test piece with sforzandi on these parts: Beethoven 1 II has none on the key path.
5. **A check across eras:**
   - the Romantic lean (hold 50 ms, tau 200 ms) and the Baroque one (40/120) heard on a piece of each;
   - the fp, rfz and sfp variants, if the files draw them differently.
6. **Seen on the way, not the sforzando's:**
   - the bassoon's D3 at piano (expression 47) settles 21.5 cents flat;
   - its F2 starts 113-130 cents low.
7. **Afterwards:** render the whole movement and its score video once the above is settled.

## Not committed yet

The changes are in src/midifile.cc, src/bassinst.cc, src/bassinst.h and src/performer.h, plus MANUAL.md,
Sforzando.md, this file and tools/sfzpitch.py. Other sessions commit the same tree, so check `git log -S` first.
