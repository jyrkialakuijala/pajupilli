# The una corda: when the pianist uses it, and how the program decides

Marks: **[web]** read on a page (section 7); **[snippet]** only in a search result, the page not read; **[owner]** the author's notes of 2026-11-29; **[measured]** on our own piano; **[memory]** general knowledge, not looked up; **[choice]** ours. Pedalling
in general: `research/pedaling.md` (2.8 for this pedal).

## 1. What it does

- **Grand:** the action shifts right. The hammers pass the leftmost string of three and strike two, with felt between the worn grooves: softer, duller **[web, owner]**. The shift is half the strings'
  distance, so both strings left meet the fresh felt **[web: Fundamentals]**. Pairs lose one string **[owner]**.
- The felt is the larger part here: over years the struck places harden; the felt between stays soft and is gentle on the overtones **[owner]**. On our piano at velocity 70, full: the level -3 .. -5.5 dB, the
  overtones 4-8 dB weaker from the bass to C5; with the felt unchanged and only the string missed, about half of that **[measured]**.
- **Colour more than softness.** The main effect is timbre; played loud with it down, a grand is almost as loud; the attack is less percussive and the after-sound larger against the prompt sound **[web: Fundamentals]**. A comparison of all 88
  notes found the una corda's tone with a less clear two-stage decay and more beating **[snippet: RWTH 2019; its file could not be read]**. The string not struck is set going by the others **[web, snippet: Weinreich, Southampton 2024]**.
- **Upright:** the hammers rest nearer: softer, the same tone **[web]**. Soft pedalling by degrees works there.
- **Half a pedal on a grand is disputed.** The owner's notes recommend it (fresher felt, hardly less level); Fundamentals of Piano Practice calls it "not recommended", its effects "unpredictable, uneven", and knows no composer who wrote for it. Other
  writers press it "in a variety of ways" for colours **[web: Cross-Eyed Pianist]**. Our model is even by construction, so it has the colour without the risk: an advantage a real grand may lack.
- No source read gives a figure in dB for the pedal. Ours are our model's.

## 2. When, in jazz

Mostly **[owner]**: the web search found nothing that says which jazz pianists use it or where (an article on touch in jazz piano does not mention it).

| Moment | Why | How deep | Here |
|---|---|---|---|
| a solo ballad, a rubato intro | intimate; the hammer's attack is too bright | full | built |
| comping behind a breathy horn, a muted trumpet, a soft singer | the chords under their brightness | half | built (a soft lead) |
| the second A, a quiet bridge, the start of a chorus | another colour without another touch | half | built (the tune again); chorus and bridge not found |
| a bright, hard room | takes the edge off | partial | not built |
| high fills, ostinatos | shimmer behind | half | not built |
| a loud passage | never to mend loud playing: the fingers first | none | built (kept up) |
| before a build | let go first, so that the opening is heard | none | built (the rise to come) |

The left foot is then not free to tap (`Pocket.md` 1.5: the taps stop).

## 3. When, in the Baroque on a modern piano

- No sources found that recommend it for Bach or Scarlatti, nor Schiff's view of it. The general advice is on the *sustaining* pedal: sparingly **[snippet]**. The music has no dynamics of touch: the harpsichord's means are registration, two manuals, echo **[snippet]**.
- So the only Baroque reason is **registration**: an echo or a repeat on "the other manual", a whole phrase or section in another colour, changed only at joints, never as a swell **[choice]**. Not for a line's shape: the touch does that (`Baroque.md`).
- Against: the pedal veils the attack, and Baroque articulation lives on the attack.
- Built: the director's echoes may be answered with half a pedal (`PJ_UNACORDA_ECHO`, off).

## 4. When, otherwise

- **Beethoven** is the composer who marks it: in the slow movement of the Fourth Concerto he uses the degrees of the shift of his piano (one, two, three strings), and the return is an unfolding of the timbre, not a jump in loudness **[snippet: Jander]**; he gives exact places for lifting it **[web]**; in the late sonatas it belongs to the composition **[snippet]**. The modern piano cannot shift to one string of three.
- **Notation:** *una corda* .. *tre corde* (*tutte le corde*); otherwise it is the player's discretion **[web]**. Many use it merely to play pianissimo; one author calls this wrong use **[web]**.
- **Chopin, op. 10 no. 3:** Chiu uses it to blur the background behind a sharp melody **[web]**: a planar use (foreground, background), which a single pedal for both hands does not give; a thought for the voicing.
- **Debussy, Ravel:** for veiled colours **[memory]**; Debussy rarely marked his pedals **[snippet]**.
- Nothing found on Schubert.
- **Colour words:** four pianists asked for "velvety" combined heavy soft pedal with part-soft-pedalling; one of the four never used it **[paper: `research/pedaling.md` 2.8]**. It is a habit as much as a rule.
- **The file collection:** none of the 301 files presses it, so there is no corpus to learn from.

## 5. How the director says it, and the pianist answers

The director speaks in intentions and each musician carries them out on its own instrument (`src/director.h`). It already has the word for this: the **mute**. It puts the mutes on for the thin, quiet or
echoing phrases of a slow piece (up to 76 a minute, not Baroque). Strings put their mutes on, a trumpet changes to its muted kind; **the pianist presses the una corda** **[built]**. One intention, three instruments, one veil over the band at the same phrase.

| The director says | The strings | The trumpet | The pianist |
|---|---|---|---|
| mutes on (tick) | bridge mutes | muted trumpet | soft pedal, full |
| mutes off | off | open | let go, at the next rest or bar |
| an echo (Baroque) | softer | softer | half, if asked (`PJ_UNACORDA_ECHO`) |
| nothing (a file with its own performance) | as written | as written | the pianist's own ear (6) |

A musician may decline: a pianist playing out (8 velocity over the part's median) keeps the pedal up.

**Not built, and worth it:** the answer back. A pianist who goes under the veil tells the band something: the drummer to the brushes' tips or softer ride, the bassist to fewer dead notes, and the drive `u` (`Microtiming.md`) down a little. The channel would be the drive itself: let the veil w enter it as -0.3 w.

## 6. The pianist's own ear

Where the director is silent and the piece is jazz, the pianist decides from what is heard (`planSoftPedal`), in the same kind of equation as the pocket and the swing **[choice]**:

    dw/dt = (T - w) / 4 beats
    T = 0.15 + 0.5 quiet + 0.3 slow + 0.4 behind a soft lead + 0.25 the tune again - 0.5 the rise to come - 0.4 busy

- **quiet:** the own level under its median (10 velocity); **slow:** under 100 a minute, all at 70; **behind:** a lead (horn, voice, guitar) playing under its own median while the piano is too; **again:** half of the tune's notes of these 8 bars are the last 8's; **rise:** the next four bars over the last four; **busy:** half as many notes again as usual.
- *Anticipation:* the rise is read ahead, so the pedal goes up before the build. *Response:* the lead's softness is what has sounded. *Inertia:* a veil comes over a few bars; it never flickers.
- Pressed when w passes 0.6 (full if slow and alone, else half), let go under 0.35, only where the right hand rests or at a bar's start (the foot moves unheard) and four bars apart at the least.

Over the collection: in 94 of 301 files, the pedal down a median 3 % of the piece, at the most 52 %. The weights are chosen, not fitted: no player's data exist here. Knobs: `PJ_UNACORDA` (1; 0 none; 2 the pianist's own ear in any piece), `PJ_UNA_FELT` (0.6), `PJ_UNA_NAP` (1.8), `PJ_UNA_PAIRS` (1).

Tests to write: the pedal up is bit-identical (checked by hand); level and overtones per register; no press within four bars; none in a build; a file's own CC 67 kept; the director's mutes answered (checked by hand on one file).

## 7. Sources

Read: Wikipedia, [Soft pedal](https://en.wikipedia.org/wiki/Soft_pedal); C. Chang, [Fundamentals of Piano Practice II.24](https://fundamentals-of-piano-practice.readthedocs.io/chapter1/ch1_procedures/II.24.html); [The Cross-Eyed Pianist](https://crosseyedpianist.com/tag/piano-pedals/); [tonebase](https://tonebase.co/piano-blog-posts/piano-pedals) (it says one string is struck; the others say two); [KTH, Weinreich's lecture](https://www.speech.kth.se/music/5_lectures/weinreic/strings.html) (coupled strings; nothing on the pedal); [All About Jazz](https://www.allaboutjazz.com/the-touch-of-your-lips-part-3-the-essential-touch-in-jazz-piano) (nothing on the pedal).
Only as search results: [RWTH Aachen, ICA 2019](https://publications.rwth-aachen.de/record/770363/files/770363.pdf) (its file came back empty), [Southampton 2024](https://eprints.soton.ac.uk/499445), a Claremont/eScholarship text on Beethoven's pedalling.
