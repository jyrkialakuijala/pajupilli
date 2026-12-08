# Southern and East African choral singing: words and manner

2026-12-08. Notes for src/lyrics_bantu.cc (the words) and src/sing_african.cc (the choir's manner). Written from
what is generally known of the languages and the styles (sources at the end, from memory: no web research was done in
this round); what the model does with each point is in SingerDesign.md 17 and the files' own heads.

## The words

isiZulu (zu), isiXhosa (xh), Sesotho (st) and Kiswahili (sw) are Bantu languages with regular spelling.

- **The syllable is open**: consonants, then a vowel. A Western hyphenation that leaves a consonant at a syllable's
  end ("phon-do", "kwen-kos'") is not the language's: the consonant begins the next syllable (u-pho-ndo). A nasal
  before a stop is part of one onset (prenasalised: mb nd ng nj nk nt mp), not a syllable's end.
- **Syllabic nasals**: a nasal can be a syllable alone and carries a note: Zulu/Xhosa um-ntwana (m), Swahili m-tu,
  m-toto, n-chi, Sesotho m-me, n-na, and Sesotho's final -ng (ŋ: "haholong"). In a score it has its own note or is
  written with the next syllable; the score decides.
- **Vowels**: five letters. Zulu, Xhosa, Swahili: a ɛ i ɔ u; in Zulu and Xhosa the mid vowels are closer (e o) when
  the next syllable has i or u. Sesotho has seven (or nine) qualities on the five letters: i, e̝ (near-close), ɛ, a,
  ɔ, o̝ (near-close), u; the spelling does not tell them apart (Morena mo̝-rɛ-na, boloka bo̝-lɔ-ka, setjhaba
  se̝-tjʰa-ba, heso hɛ-so̝). The class prefixes mo- bo- lo- ho- and se- le- (and ke, re) have the near-close ones.
- **Length and weight**: the last syllable but one of a word is long in speech at a phrase's end and carries the
  weight; in song the music gives the lengths. Swahili's stress is on the same syllable.
- **Tone**: Zulu, Xhosa and Sesotho are tonal; in choral song (makwaya above all) the tune overrides speech tone,
  which composers and critics have discussed since the 1920s. Not sung against the melody here.
- **Stops**: three series in Zulu and Xhosa: aspirated ph th kh; plain p t k, which are ejective; voiced. b is
  implosive (ɓ), bh a "depressor" (breathy) b. Sesotho: ejective p t k, aspirated ph th kh, kg (kxʰ), tl tlh
  (lateral affricates), ts tsh, tj tjh. Swahili: plain stops, implosive b d g j in careful descriptions.
- **Laterals**: hl ɬ (voiceless lateral fricative), dl ɮ (voiced), in Zulu, Xhosa and Sesotho (hl, tl, tlh).
- **Other**: sh ʃ, tsh tʃ (Xhosa with breath), j dʒ, ny ɲ, ng ŋg (Zulu, Xhosa, Swahili), ŋ alone in Sesotho's ng
  and Swahili's ng'; Xhosa ty dy (palatal stops), rh (x), kr (kx), gr (ɣ); Swahili's th dh gh kh from Arabic
  (θ ð ɣ x); Sesotho (Lesotho's spelling) li lu = di du, oa ea = wa ya, ch = tʃʰ; Sesotho r uvular or rolled.
- **Clicks**: c dental (ǀ), q (post)alveolar (ǃ), x lateral (ǁ); each plain, aspirated (ch qh xh), voiced (gc gq
  gx), nasal (nc nq nx), and more in Xhosa (nkc, ngc: prenasalised and breathy nasal). A click needs two closures
  at once and a rarefaction between them; the voice model has one constriction. Sesotho has one click series (q,
  qh, nq). Swahili has none.

The voice's stand-ins: see src/lyrics_bantu.h. Ejectives and implosives would need the larynx as a piston; breathy
voice on a consonant would need the folds' opening set for one sound: both open (SingerDesign.md 12 row 9).

## The choir's manner

- **Makwaya** ("choir", from the mission schools, late 19th century on): four-part SATB hymn writing after the
  Wesleyan and American hymn books, in tonic sol-fa, sung by school, church and community choirs: Enoch Sontonga's
  "Nkosi Sikelel' iAfrika" (1897, isiXhosa; later verses by S. E. K. Mqhayi; Sesotho words by Moses Mphahlele 1942;
  in Kiswahili "Mungu ibariki Afrika", Tanzania's anthem), John Knox Bokwe, Tiyo Soga, R. T. Caluza, J. P.
  Mohapeloa in Sesotho. The sound: a full, open-throated chest-dominant tone, little vibrato, firm block rhythm,
  the bass strong and often moving, parallel motion, the choir entering as one after the conductor's breath. East
  African kwaya (Tanzania, Kenya) is the same family.
- **Mbube** (Solomon Linda and the Evening Birds, "Mbube", 1939): men's a cappella: one high lead (falsetto or a
  high tenor), one alto, one tenor and the rest basses; loud, "bombing"; the bass ostinato I-IV-I6/4-V7 carries it;
  the lead calls and improvises over the group.
- **Isicathamiya** (from -cathama, to walk softly, "on tiptoe"; the hostel choirs' night competitions; Ladysmith
  Black Mambazo from the 1960s): the same line-up, made soft and blended: quiet dynamics, a very smooth blend,
  straight tone, the whole group sliding into chords together, a soft falling glissando off phrase ends, swells on
  held chords, soft percussive consonants and clicks as rhythm; the lead (Joseph Shabalala's light tenor) calls,
  the group answers, the answer beginning on the call's last note. Balance: the basses are many and the top parts
  one voice each, so the bass line is the strongest.
- **Call and response** runs through all of it and through the work songs ("Shosholoza", sung by migrant miners,
  the leader's call answered by the gang): the leader a little ahead and free, with slides and its own ornaments;
  the group plain, together and in time; overlap at the seam.
- "Siyahamba" (a Zulu church song, published by Anders Nyberg 1984): makwaya manner, a walking rhythm.

## What the model takes from this

See src/sing_african.h for the amounts; they are first values chosen from the descriptions above, not measured from
recordings: a measurement of vibrato extent, bass balance and slide lengths from a few commercial recordings would
be the next step (no recordings are in the corpus).

## Sources (from memory)

- Veit Erlmann, *African Stars: Studies in Black South African Performance* (1991); *Nightsong: Performance, Power,
  and Practice in South Africa* (1996): isicathamiya and mbube, the line-up, the competitions.
- David Coplan, *In Township Tonight!* (1985, 2nd ed. 2007): makwaya, the mission choirs.
- David Rycroft, "Nguni vocal polyphony", Journal of the International Folk Music Council 19 (1967): non-simultaneous
  entries, call and response, the overlap.
- C. M. Doke, *The Phonetics of the Zulu Language* (1926); Doke and Mofokeng, *Textbook of Southern Sotho Grammar*
  (1957): the sounds, the Sesotho vowels.
- P. Ladefoged and I. Maddieson, *The Sounds of the World's Languages* (1996): clicks, ejectives, implosives,
  lateral fricatives.
- E. O. Ashton, *Swahili Grammar* (1944): the spelling and stress.
- Gregory Barz, *Performing Religion: Negotiating Past and Present in Kwaya Music of Tanzania* (2003).
