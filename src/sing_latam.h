// The singing manners of South and Latin America on Spanish and Portuguese words (the owner, 2026-12-08;
// research/singing_latin_america.md; SingerDesign.md 17, step 9). A manner is the lead singer's way with a
// song of its tradition: where its notes fall against the band's beat, how loud and how wide its dynamics,
// which notes carry a vibrato and from when, the pitch's gestures between and into notes, the breath in the
// tone, the microphone's distance. The classical default the tree gives a score with words (a vibrato all
// through every note, the Romantic rubato toward a phrase's goal, a concert dynamic) is wrong for all of them.
//
//   bossa nova   (João Gilberto, Astrud Gilberto, Nara Leão): near speech level, the breath in the tone, the
//                microphone close and the room little; no vibrato (a trace late in some phrases' last long
//                note); the dynamics narrow, no climax; the time floating against the guitar: a phrase begun
//                late and caught up, or carried ahead of the bar, or lying behind throughout (canto falado);
//                long last notes not held to their written end.
//   samba / MPB  a fuller voice, bright, the syncopated syllables crisp and a little ahead with the tamborim,
//                little vibrato.
//   bolero       warm legato, behind the beat, soft beginnings, portamento between a phrase's notes, the
//                vibrato coming in a third into the long notes.
//   ranchera     the full voice, long notes held with a wide vibrato and a swell, the cry into a note (from
//                below) and the break upward at its end (the quiebre; the falsete's flip as a pitch gesture
//                only: the voice has no second register to flip into).
//   tango canción (Gardel): the fraseo: the accompaniment strict, the syllables late after a strong beat and
//                hurried onto the next (or hurried and waiting), a phrase begun after its beat; dramatic
//                dynamics phrase against phrase, portamento, a quick vibrato on the phrases' last notes.
//   huayno       a high, bright, tight voice, straight or with a fast narrow vibrato, the upward break at a
//                note's end before a lower one, a grace from the note above, the fall at a phrase's end, all
//                on the melody's own (pentatonic) steps.
//   yaraví       slow and sad: soft, behind the beat, the phrase sinking to its end, a narrow vibrato, falls.
//
// Recognised (chooseLatam) on American Spanish or Brazilian Portuguese words by the piece's title, names and
// file name, and for Brazilian words by the accompaniment's syncopation; PJ_SINGER_MANNER=bossa|samba|bolero|
// ranchera|tango|huayno|yaravi forces one on any words, =0 (or none) turns them off. The parts apart:
// PJ_LATAM_CLOCK (x the timing, 1; 0: the written times), PJ_LATAM_GESTURES (x how often the pitch gestures
// come, 1; 0: none), PJ_LATAM_LEVEL (x the level's and the range's change, 1), PJ_LATAM_VIB (0: the default's
// vibrato), PJ_LATAM_NEAR (x the microphone's change, 1), PJ_LATAM_AIR (x the breath in the tone, 1),
// PJ_LATAM_LARYNX (x the larynx's rise, 1). PJ_LATAM_TRACE=1: each note's plan.
#ifndef PAJUPILLI_SING_LATAM_H_
#define PAJUPILLI_SING_LATAM_H_

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "lyrics.h"
#include "singline.h"

namespace pajupilli {

struct SungNote;
struct HeardNote;

enum class LatamKind { kNone, kBossa, kSamba, kBolero, kRanchera, kTango, kHuayno, kYaravi };

// A manner's numbers that hold for the whole song.
struct LatamManner {
  LatamKind kind = LatamKind::kNone;
  const char* name = "";
  float levelDb = 0;     // the level against the default manner's, dB
  float range = 1;       // x the dynamics' range round the voice's mezzo forte
  float air = 0;         // breath in the tone (the line's air row), 0 .. 1
  float adduct = 1;      // x the folds' opening (under 1: pressed, brighter)
  float larynxCm = 0;    // the larynx against the classical school's low one, cm (negative: higher, the tract shorter)
  float releaseS = 0.45f;  // a free note's letting go, s
  float nearDb = 0;      // the close microphone over the default's, dB
};

// The plan for one singer's part.
struct LatamPlan {
  LatamManner m;
  std::string why;                // (for the log)
  std::vector<float> clock;       // each note's beginning against its written time, s
  std::vector<float> vibX;        // x the vibrato's depth (0: none)
  std::vector<float> vibFrom;     // where in the note it comes in, a share of its length
  std::vector<float> vibHz;       // x its rate
  std::vector<float> db;          // the note's own level step, dB
  std::vector<float> swellDb;     // ... and its swell at its middle, dB
  struct Bump { double from = 0, to = 0; std::vector<std::pair<double, float>> pts; };
  std::vector<Bump> pitch;        // the pitch gestures, cents against the note sung then, in time order
  std::string said;               // (what was planned, for the log)
  bool on() const { return m.kind != LatamKind::kNone; }
  // The pitch gestures at a time of the song, cents.
  float pitchAt(double t) const;
  // The level meant for note i at x of its length (0 .. 1), from the default manner's (dB against mezzo forte).
  double wantDb(double want, size_t i, double x) const;
  // Note i's vibrato (len: its sung length, s): the default's depth, delay and rate changed to the manner's.
  void vib(size_t i, double len, double* depth, double* delay, double* hz) const;
};

// The manner for a part with these words. about: the piece's title, names and file name. notes: the sung part;
// heard: the other parts' notes. A manner with kind kNone: the default.
LatamManner chooseLatam(LyricLang lang, const std::string& about, const std::vector<SungNote>& notes, const std::vector<HeardNote>& heard, std::string* why);
// By its name ("bossa", "tango", ...; kNone's if there is none such).
LatamManner latamByName(const std::string& name);

// The singer's clock in the manner: the notes' beginnings and ends moved (plan->clock: by how much), then each
// note's vibrato, level and the pitch gestures planned on the moved times. first: each phrase's first note;
// weight: each syllable's weight (0 .. 1); singer: which singer of the rendering;
// woman: a woman's voice, whose pitch line has made its step before the note (a slide is let go earlier).
void planLatam(LatamPlan* plan, std::vector<SungNote>* notes, const std::vector<int>& first, const std::vector<float>& weight, uint32_t singer, bool woman);
// What the manner puts on the singer's line before it is solved (the breath in the tone).
void latamLine(const LatamPlan& plan, const std::vector<SungNote>& notes, const std::vector<int>& first, SingLine* line);

}  // namespace pajupilli

#endif  // PAJUPILLI_SING_LATAM_H_
