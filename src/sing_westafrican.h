// West African singing manners on the lead singer (JazzSinger): the Mande jeli's (jeliya: the praise singer of
// Mali, Guinea, the Gambia) and Yoruba song's, and the lexical tones of both in the sung line. A manner is a set
// of small gestures laid on the notes as written: nothing here moves a written pitch, and the notes' times are
// kept but for the Yoruba lead's lag behind the beat.
//
// The jeli (Bambara / Mandinka words; PJ_SINGER_WAF=jeli):
//   Two ways of delivery, told apart phrase by phrase. The donkili is the song: the fixed refrain, metred and
//   full-voiced. The sataro (tariku) is the declaimed praise line: quick, a syllable a note, on a few reciting
//   notes, each line one breath that begins high and loud and comes down in terraces to the tonic (the "tumbling
//   strain"). A phrase is taken for sataro when it has five notes or more, nearly every one a new syllable, the
//   usual time from note to note a quarter of a second or less (seven in ten of its notes that quick) and a third
//   of its steps repeated notes.
//   - The breath-shaped line (SingerDesign.md 3.9, 6.6): along a sataro line the level falls from
//     +PJ_JELI_START_DB (3) to -PJ_JELI_END_DB (5) against the level the line would have had, by the breath's
//     pressure, and the voice goes from pressed and open-mouthed (bright) to easier and less open, as the air
//     goes. PJ_JELI_DESCENT (1) scales both; 0: none.
//   - The voice: tense, bright, penetrating: the folds pressed a little and the mouth opened a little throughout
//     (PJ_JELI_TENSE, 1; 0: none), the chorus half of it.
//   - Straight tone: no vibrato but a quick narrow shake over the last third of a long note (0.7 s and more:
//     PJ_JELI_SHAKE_CENTS 9 asked, about 8 either way sung, PJ_JELI_SHAKE_HZ 6.8). PJ_JELI_STRAIGHT=0: the singer's own vibrato.
//   - Ornaments, the lead's: a quick mordent to the scale's next note above at the beginning of some longer
//     donkili notes on a strong beat (PJ_JELI_MORDENT 0.25 of them; the scale is the part's own notes), and a
//     fall off a sataro line's last note (PJ_JELI_FALL_CENTS 150 over its last 120 ms) when it is long enough.
//   The chorus (a second and further singers of the piece) sings the donkili straight, without the ornaments.
//
// Yoruba song (Yoruba words; PJ_SINGER_WAF=yoruba): the lead and chorus of juju, apala and highlife.
//   - The lead (the piece's first singer) sings relaxed behind the beat: each phrase PJ_YORUBA_LAG_MS (30) late,
//     between 0.6 and 1.4 of it by the phrase; a little vibrato late in long notes.
//   - The chorus (the other singers) answers on the beat, straight-toned (its thirds are the score's).
//
// Lexical tone (SingerDesign.md 8.4), both: where the words' tones are known (lyrics_westafrican.h) a syllable's
// tone against the one before it is a light gesture at the note's beginning: after a lower tone the note is
// approached from below with a glide up (PJ_WAF_TONE_CENTS, 90 cents a tone step asked, of which the voice's
// pitch line gives about half, over PJ_WAF_TONE_RISE_MS 140),
// after a higher tone it is fallen into from above (0.7 of that, over PJ_WAF_TONE_FALL_MS 100); a falling or
// rising tone on one syllable the same, longer; a phrase's last low tone sinks a little at its end. Where the
// melody already moves the way the tones do the gesture is 0.6 of this. PJ_WAF_TONE (1; Mande words 0.5 of it:
// PJ_WAF_TONE_BM) scales the depth; 0: none. The share of the melody's steps that go the way of the tones is
// said in the log.
//
// PJ_SINGER_WAF=0: no manner (the words are still read); jeli or yoruba: that manner whatever the words.
#ifndef PAJUPILLI_SING_WESTAFRICAN_H_
#define PAJUPILLI_SING_WESTAFRICAN_H_

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace pajupilli {

struct SungNote;

struct WestAfricanManner {
  enum Kind { kJeli, kYoruba };
  Kind kind = kJeli;
  bool chorus = false;
  struct Note {
    float db0 = 0, db1 = 0;        // the level against the line's, at the note's beginning and end (dB)
    float press0 = 1, press1 = 1;  // x the folds' opening (under 1: pressed, brighter)
    float open0 = 0, open1 = 0;    // + the mouth's opening
    float toneCents = 0, toneMs = 0;  // the tone's gesture: the pitch begins this far off the note and reaches it in this time
    float endCents = 0, endMs = 0;    // ... and leaves the note by this much over its last part (a fall; a final low tone)
    float mordentCents = 0;           // a quick mordent to this far above at its beginning (0: none)
    bool sataro = false;
  };
  std::vector<Note> note;
  bool straight = true;   // no vibrato but the shake at a long note's end
  float shakeCents = 9, shakeHz = 6.8f;
};

// The manner for a singer's part, or nothing when the part is of another tradition. notes: the part's notes (the
// Yoruba lead's lag moves their times); phrases: each phrase's first note and count; newSyl: whether a note
// begins a syllable; lang: the words' language (a LyricLang; -1: no words); singer: which of the piece's singers
// (0: the first, the lead). Says what it chose on stderr.
std::shared_ptr<const WestAfricanManner> westAfricanManner(std::vector<SungNote>* notes, const std::vector<std::pair<int, int>>& phrases,
                                                           const std::vector<char>& newSyl, int lang, uint32_t singer, const char* voice);

// The manner on a note's vibrato (index < 0: a singer who follows a lead, with no words of its own).
void westAfricanVib(const WestAfricanManner& m, int index, double len, double* depthCents, double* delay, double* hz, bool* quicken);

// The level the manner means at a note's middle, against the line's (dB).
float westAfricanMidDb(const WestAfricanManner& m, int index);

// The manner at a moment of a note (t s into it, of len s): added to the pitch aimed at (cents), multiplied on the
// breath's pressure and the folds' opening, added to the mouth's opening.
void westAfricanFrame(const WestAfricanManner& m, int index, double t, double len, float* aimCents, float* breath, float* adduct, float* open);

}  // namespace pajupilli

#endif  // PAJUPILLI_SING_WESTAFRICAN_H_
