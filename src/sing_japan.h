// The Japanese manners of the lead singer (the owner, 2026-12-08: "the min'yō and enka manner with kobushi";
// SingerDesign.md 3.6, 6.5, 14, 17; research/singing_japanese.md): what a singer of Japanese words does to the
// pitch, the breath and the vibrato of the notes a score gives, planned once for the part before it is sung.
//
//   min'yō (the folk song, metred: Sōran Bushi, Yagi Bushi):
//     - almost no vibrato: the singer's own x PJ_JA_MINYO_VIB (0.15);
//     - kobushi: quick turns inside a held syllable, on the piece's own scale (the five notes it is written in:
//       yō, min'yō, in or ritsu as it comes), 2 to 5 notes of 60 to 100 ms each, at the end of a syllable's last
//       note: most of the held notes (clearly longer than the part's usual one) before a descent, fewer of the
//       others, not two notes in a row nor within 1.5 s;
//     - yuri: a slow wide wavering on a long note (PJ_JA_YURI_HZ 3.6, PJ_JA_YURI_C 70 cents either way, two to
//       four counted waves, growing, a little faster at the end);
//     - the release: a phrase's last note cut off with a short flick upward (most), or let fall (a few).
//   enka (the ballad with a Western band):
//     - kobushi on chosen notes: once a phrase (twice in a long one), on a long note before a descent, 2 to 4
//       notes of 80 to 120 ms;
//     - the phrase's last note, when long: straight at first, then a strong wide vibrato (PJ_JA_ENKA_VIB_C 70
//       cents either way at PJ_JA_ENKA_VIB_HZ 5.0, from PJ_JA_ENKA_VIB_DELAY 0.4 of the note, blooming over
//       0.35 s); the other notes' vibrato the singer's own x PJ_JA_ENKA_VIB_REST (0.6);
//     - shakuri: a note reached by a leap up bent into from the scale's note below (at most 200 cents, 120 to
//       180 ms);
//     - the sob: at the beginning of a phrase that holds the song's high notes, the pitch dipped and brought
//       back (PJ_JA_SOB_C 120 cents, 110 ms) with the breath caught and pressed (a pitch and pressure gesture);
//     - the fall: the pitch let go downward over a phrase's last 130 ms, with the breath.
//   Each kobushi note begins with a small catch of the breath (the knot: PJ_JA_KNOT_DB -2.5 dB for 30 ms).
//   The pitch asked is a little ahead of the pitch wanted (PJ_JA_LEAD_MS, 10), since the voice follows with a lag;
//   a kobushi's step glides over PJ_JA_KOBUSHI_GLIDE_MS (24; a third more for each semitone over the first).
//
// The manner is chosen for a part with Japanese words (lyrics_ja.h): by the score's title and names (節 bushi,
// 民謡 min'yō, 音頭 ondo, 追分 oiwake, 甚句 jinku: min'yō; 演歌 enka: enka), else by the music: five notes and no
// band: min'yō; five notes, a band and a slow song: enka; anything else is sung plainly. PJ_JA_MANNER=minyo, enka
// or off forces it (also for words in another language). PJ_JA_KOBUSHI x how often (0: never), PJ_JA_KOBUSHI_MS x
// the notes' length, PJ_JA_KOBUSHI_DEPTH x their distance, PJ_JA_YURI, PJ_JA_SHAKURI, PJ_JA_SOB, PJ_JA_FALL x how
// often (0: never), PJ_JA_SEED another draw. PJ_JA_LOG=1: every gesture planned, a line each.
#ifndef PAJUPILLI_SING_JAPAN_H_
#define PAJUPILLI_SING_JAPAN_H_

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace pajupilli {

struct SungNote;

class JapanManner {
 public:
  enum Kind { kMinyo, kEnka };
  Kind kind() const { return kind_; }
  // The gestures, once the part's phrases are known. phraseFirst: each phrase's first note; lastOfSyl: whether a
  // note is its syllable's last (a melisma's earlier notes are not); singer: which singer of the rendering.
  void plan(const std::vector<SungNote>& notes, const std::vector<int>& phraseFirst, const std::vector<char>& lastOfSyl, uint32_t singer);
  // At tin seconds into note i's sung part of len seconds:
  // the cents added to the pitch aimed at;
  float cents(int i, double tin, double len) const;
  // x the breath's pressure;
  float breath(int i, double tin, double len) const;
  // the vibrato: *scale x the singer's own, or with *depth >= 0 that many cents either way at *hz.
  void vibrato(int i, double tin, double len, float* scale, float* depth, double* hz) const;

  // A note's plan (for the tests and the log).
  struct Note {
    std::vector<float> kob;     // the kobushi's notes, cents from the note's own pitch, in order
    std::vector<float> kobLen;  // ... and each one's length, s
    float kobTail = 0;          // ... and how much of the note is left after it, s
    float yuriC = 0, yuriHz = 0, yuriFrom = 0;  // the yuri: cents either way, waves a second, where in the note it begins (s)
    int yuriWaves = 0;
    float shakuriC = 0, shakuriS = 0;  // bent into from this many cents under, over this long
    float sobC = 0, sobS = 0;          // the sob's dip and its length
    float endC = 0, endS = 0;          // the release: cents the pitch moves over the last endS (+: the flick up, -: the fall)
    float vibC = -1, vibHz = 0, vibDelay = 0;  // a vibrato of the manner's own (cents either way; < 0: none)
    float vibScale = 1;                // x the singer's own vibrato
  };
  const std::vector<Note>& notes() const { return plan_; }
  std::string scaleName() const { return scaleName_; }

 private:
  friend std::shared_ptr<JapanManner> japanMannerFor(bool, const std::vector<SungNote>&, const std::vector<double>&, const std::string&, std::string*);
  double asked(const Note& n, double tin, double len) const;
  Kind kind_ = kMinyo;
  std::vector<Note> plan_;
  std::vector<int> scale_;  // the piece's pitch classes
  std::string scaleName_;
};

// Whether the director's own ornaments (trills, appoggiaturas, mordents, turns: Europe's) are left out of a piece
// with these sung words: when they are Japanese (the singer's kobushi are its ornaments), with the line that says
// so. PJ_JA_ORNAMENTS=1: written in all the same.
bool japanOrnamentsOut(const std::vector<std::string>& texts);

// The manner for a part (nullptr: none, sung as before), with the line that says which and why. japanese: the
// part's words are Japanese; others: when the other parts' notes begin; about: what the piece says of itself (its
// file's name, title and names).
std::shared_ptr<JapanManner> japanMannerFor(bool japanese, const std::vector<SungNote>& notes, const std::vector<double>& others, const std::string& about, std::string* why = nullptr);

}  // namespace pajupilli

#endif  // PAJUPILLI_SING_JAPAN_H_
