// The blues, gospel and soul singer's manner (2026-12-08): what the lead singer (src/jazzsinger.h) does when the
// piece is one of the African American vocal traditions. A manner on top of the jazz school's voice, planned once
// for the whole part before it is sung:
//   - blue notes as sung pitch: the minor third over a major or dominant chord pushed up towards the neutral third
//     and bent into over the note's first part, the seventh low over a dominant chord (towards 7/4), the flat fifth
//     a slide between the fourth and the fifth; by the harmony the singer hears (the other parts' notes);
//   - runs: on a long note the pentatonic riff in quick notes, landing on the written note (or on the next one) on
//     a beat; flips (a quick upper neighbour and back); more of them as the song goes on and at repeated words;
//   - delivery: the scoop from below into accented notes, the fall-off at a phrase's end, the vibrato late (soul:
//     wide, at the end of a held note; gospel: a quick shimmer; blues: at the phrase's last note), the phrase begun
//     behind the beat, a squall as a peak of level and brightness, low quick notes half spoken;
//   - a gospel choir (three singers or more): the first sung part is the lead, the others the response: straight
//     tone, no ornaments, on the beat, the backbeat accented, a vamp's repeats rising.
// Recognised from the piece (soulRecognise's rules; the log line says which and why), with English words;
// PJ_SINGER_MANNER=blues|gospel|soul forces one, =none turns it off.
#ifndef PAJUPILLI_SING_SOUL_H_
#define PAJUPILLI_SING_SOUL_H_

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "jazzsinger.h"
#include "puhuja/puhuja.h"

namespace pajupilli {

enum class SoulManner { kNone, kBlues, kGospel, kSoul };

// One sung note's manner.
struct SoulNote {
  double written = 0;            // its beginning as the score has it (s), before the lay-back
  bool blue = false;             // a blue note: `tune` is its place against equal temperament (cents), not the spectra's
  float tune = 0;
  float from = 0, fromS = 0;     // it begins `from` cents off its pitch and is on it fromS s into the note (a bend, a scoop)
  float fall = 0, fallS = 0;     // its pitch falls by `fall` cents (negative) over its last fallS s
  float vibC = -1;               // its vibrato's extent, cents either way (< 0: the singer's own), ...
  float vibDelay = 0, vibHz = 0; // ... when in the note it begins (s), its rate ...
  bool vibBloom = false;         // ... and whether it comes in slowly
  float peakDb = 0;              // a squall: the level and the brightness raised by this much at the note's middle
  bool talk = false;             // a low quick note, half spoken: its pitch sinking through it
  // A run or a flip: from `at` (s of the song) on, the pitch `cents` from the note's own; the last one is the landing.
  struct Step { double at; float cents; float meant = 0; };  // (cents: as asked of the voice; meant: as it is to sound)
  std::vector<Step> run;
  const char* runKind = nullptr;
  float laid = 0;                // how far behind the written time it begins (s)
  float breathDb = 0;            // a phrase's first note: the breath in before it raised by this much, a meant breath
};

struct SoulPlan {
  SoulManner manner = SoulManner::kNone;
  std::string why;
  bool choir = false;            // a response singer of a gospel choir
  uint32_t singer = 0;
  std::vector<SoulNote> note;    // one for each of the singer's notes
};

// What a score says of itself (its title, work, composer, rights), for the recognition; one score a process.
void setSoulScoreHint(const std::string& about);
// How many lead singers the piece has (set by the file player before their scores are): three or more is a choir.
int& soulSingers();

// Before the part is planned: is it blues, gospel or soul (nullptr: not), and then the lay-back (the notes'
// beginnings moved) and a choir's accents (the velocities). notes: the singer's, in time order, one voice.
std::shared_ptr<SoulPlan> soulBefore(std::vector<SungNote>* notes, const std::vector<HeardNote>& heard, uint32_t singer);
// After the part is planned and tuned (the keys as sung): the blue notes (the notes' cents), the bends, the runs,
// the vibrato, the falls. Prints the log line.
void soulAfter(SoulPlan& plan, std::vector<SungNote>* notes, const std::vector<HeardNote>& heard, const char* voice);
// A note's vibrato (JazzSinger::vibOf's results, changed where the manner has its own).
void soulVib(const SoulPlan& plan, int note, double len, double* depth, double* delay, double* hz, bool* quicken, bool* straight);
// One point of the voice's line: tin s into the note's sung part (len s long), at song s of the song.
void soulShape(const SoulPlan& plan, int note, double tin, double len, double song, puhuja::Synth::Expr* e);
// A phrase's sound (48 kHz) as sung, its first `breath` s the breath in before its first note `note`: the breath
// made a meant, heard one where the plan says (its last quarter second raised: the quick intake on the beat before).
void soulBreath(const SoulPlan& plan, int note, float* pcm, size_t n, double breath);

}  // namespace pajupilli

#endif  // PAJUPILLI_SING_SOUL_H_
